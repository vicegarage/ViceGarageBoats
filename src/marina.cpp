#include "marina.h"
#include "moor.h"

#include <windows.h>

#include <atomic>

#include "boats.h"
#include "carried.h"
#include "counted.h"
#include "delivery.h"
#include "dock.h"
#include "fuel.h"
#include "family.h"
#include "game.h"
#include "game_calls.h"
#include "gifts.h"
#include "hoes.h"
#include "hooks.h"
#include "icons.h"
#include "listing.h"
#include "lost_boats.h"
#include "marinas.h"
#include "made.h"
#include "menu.h"
#include "names.h"
#include "owned.h"
#include "pictures.h"
#include "rows.h"
#include "sale.h"
#include "settings.h"
#include "sky.h"
#include "upgrades.h"
#include "shop.h"
#include "blips.h"
#include "signs.h"
#include "vise.h"
#include "tables.h"
#include "where.h"
#include "words.h"

namespace marina {
namespace {

using marinas::kAll;
using marinas::kCount;

constexpr uint32_t kBuild = 1794606036;            // the only game build this was tested with
constexpr uint32_t kViceGarageItem = 0x7647A500;   // one of ViceGarage's own
uint8_t* g_base;
std::atomic<bool> g_stop{false}, g_ready{false}, g_off{false};
HANDLE g_keeper;

// Ours go in front of ViceGarage's hooks, so its go in first, right after the start. Not a moment later than needed: the game goes over its
// places once, soon after it has them, and a marina that is not among them then is never asked for a free berth.
void letViceGarageHook() {
    if (GetFileAttributesW((settings::folder() + L"\\ViceGarage.asi").c_str()) == INVALID_FILE_ATTRIBUTES) return;
    while (!g_stop && !hooks::viceGarageIn() && !tables::loaded(g_base)) Sleep(5);
}
// Our rows follow its rows at once, table by table: the game reads the save less than half a second after it has the tables, and drops
// every marina it does not know then, with the boats in it.
void letViceGarageGoFirst() {
    if (GetFileAttributesW((settings::folder() + L"\\ViceGarage.asi").c_str()) == INVALID_FILE_ATTRIBUTES) return;
    ULONGLONG tables = 0;
    while (!g_stop && !tables::has(g_base, kViceGarageItem)) {
        // It puts its rows in as soon as the game has the tables. When it has not a good while later, it is off.
        if (!tables && tables::loaded(g_base)) tables = GetTickCount64();
        if (tables && GetTickCount64() - tables > 20000) return game::logf("ViceGarage is installed but did not start");
        tables::keep(g_base, true);
        Sleep(5);
    }
}

// Parq gives up when another mod has a game function it wants, and the cars in its garages are lost then. Ours can go in front of its hooks.
// ViceGarage waits for it as well, but need not be there.
bool parqInstalled() {
    WIN32_FIND_DATAW f;
    const HANDLE h = FindFirstFileW((settings::folder() + L"\\vise-parq-garage*.asi").c_str(), &f);
    return h != INVALID_HANDLE_VALUE && FindClose(h);
}
void letParqGoFirst() {
    if (!parqInstalled()) return;
    for (int i = 0; i < 1000 && !g_stop && !hooks::othersIn(); i++) Sleep(10);
    game::logf(hooks::othersIn() ? "Parq is here too: ours goes in front of its hooks" : "Parq is installed but did not start its garages");
}

// Runs from the mod's start: the rows must be there before a save that holds a marina is read. Puts them back if the game reads its
// tables again. The thread holds the module until VISE stops the mod.
DWORD WINAPI keepRows(void* module) {
#ifdef VGB_TEST_LATE  // a test build: this thread sleeps while the save is read
    while (!g_stop && !tables::has(g_base, kAll[0].item)) Sleep(100);
#endif
    if (!g_stop) letParqGoFirst();
    if (!g_stop) letViceGarageHook();
    const char* why = nullptr;
    if (!g_stop) {
        tables::loaded(g_base);  // they have to know where the game is before the first hook is called
        why = hooks::add(g_base);
        g_off = why != nullptr;
        if (!why) hooks::recall(), dock::recallOut();  // after a hot reload: the boats the copy before knew, and the one out
    }
    if (!g_stop) letViceGarageGoFirst();
    if (!g_stop) {
        tables::keep(g_base);  // before anything else
        if (why) game::logf("the marinas are off: %s", why);
        bool named = false;
        ULONGLONG waiting = GetTickCount64(), told = 0;
        while (!why && !g_stop) {
            const bool all = tables::keep(g_base);
            if (all && listing::add(g_base)) {
                const settings::Settings s = settings::now();
                for (int g = 0; g < kCount; g++) listing::setPrice(g, s.dollars[g]);
            }
            if (all && !named) {  // after the rows: those are in a hurry
                named = true;
                if (const char* no = names::add()) game::logf("the marinas have no names: %s", no);
                if (const char* no = delivery::add()) game::logf("the delivery app can't refuse a boat: %s", no);
                if (const char* no = counted::start(g_base)) game::logf("boats take spaces of the cars' count at the Pay 'n' Spray: %s", no);
                if (const char* no = icons::answer()) game::logf("the app's buttons don't work for the marinas: %s", no);
                else if (const char* not_ = icons::onMap()) game::logf("the map can't go to the marinas: %s", not_);
            }
            g_ready = all;
            const ULONGLONG now = GetTickCount64();
            if (all) waiting = now, told = 0, g_off = false;
            else if (now - waiting > 60000 && (!told || now - told > 300000)) told = now, g_off = true, game::logf("the marinas are off for now: %s", tables::whyNot());
            settings::save(), lost_boats::disk();
            Sleep(5);
        }
        settings::save();
        g_ready = false;
        tables::freePlaces();
    }
    FreeLibraryAndExitThread(static_cast<HMODULE>(module), 0);
}

bool owns(int g) {
    for (uint32_t who : {calls::kOwnerA, calls::kOwnerB})
        if (calls::ownedCount(who, kAll[g].item) > 0) return true;
    return false;
}

// The furthest home, from the game's property list.
int homeOwned() {
    constexpr uint32_t kStride = 0x40, kHomes[6] = {0, 0, 0x2BFC1C7D, 0x3BBF01DD, 0x5C9C70E7, 0x01C675FB};
    const uint8_t* list = g_base + where::rva(where::kProperties);
    uint8_t* p = nullptr;
    uint16_t n = 0;
    bool has[6] = {};
    if (!rows::copy(&p, list, 8) || !rows::copy(&n, list + 8, 2) || !p) return 0;
    uint32_t r[kStride / 4];
    for (int i = 0; i < n && rows::copy(r, p + size_t(i) * kStride, kStride); i++)
        for (int h = 2; h < 6; h++) has[h] |= r[0] == kHomes[h] && r[2] == 2;
    return sale::homeReached(has);
}

// Says to the game what it says by itself at its own garages, when the player comes to a marina and goes. All but that the player is at the
// spots (kind C604915F): a stored vehicle driven away from those becomes the one in use, and that is never a boat.
class AtMarinas {
public:
    // After a hot reload: the game goes by what the copy before told it, so this one goes on from there.
    void goOn() {
        char t[40] = "";
        unsigned who = 0;
        int at = -1;
        if (!GetEnvironmentVariableA(kTold, t, sizeof(t)) || sscanf_s(t, "%d %u", &at, &who) != 2 || at < 0 || at >= kCount || !who) return;
        at_ = at, who_ = who;
        game::logf("the player was at %s already", kAll[at_].name);
    }
    void saveLoaded() { at_ = -1, remember(); }
    void look(const calls::Handle& ped, const calls::Vec& p, uint32_t who, const bool (&owned)[kCount]) {  // who: the character played
        int here = sale::nearBy(p.x, p.y, at_);
        if (here >= 0 && !owned[here]) here = -1;
        if (here != at_ || (at_ >= 0 && who && who != who_)) {
            if (at_ >= 0) {
                dock::leaving(ped);
                say(hooks::leave, hooks::kOnProperty), say(hooks::leave, hooks::kNear);
                game::logf("the player left %s", kAll[at_].name);
            }
            at_ = who ? here : -1, who_ = who;
            if (at_ >= 0) {
                say(hooks::enter, hooks::kNear), say(hooks::enter, hooks::kOnProperty);
                game::logf("the player is at %s", kAll[at_].name);
            }
            remember();
        }
    }
    // The game puts stored vehicles out frozen and lets them go when it hears that the player came into the garage itself; then that they left
    // again, as the player has to go slowly until it does.
    void letGo(const calls::Handle& ped) {
        if (at_ < 0 || GetTickCount64() < next_) return;
        next_ = GetTickCount64() + 100;
        const auto held = [&] { const calls::Handle v = calls::vehicleOf(ped); return v && calls::frozen(v); };
        if (!held()) return;
        say(hooks::enter, hooks::kInGarage);
        bool still = true;
        for (const ULONGLONG end = GetTickCount64() + 2000; still && GetTickCount64() < end; still = held()) host::wait(0);
        say(hooks::leave, hooks::kInGarage);
        game::logf(still ? "the game did not let the moored boat go" : "the moored boats can be driven");
        if (still) next_ = GetTickCount64() + 5000;
    }
private:
    static constexpr const char* kTold = "ViceGarageBoats-at";
    static constexpr uint32_t kGarageArea = 0x6622AA8C;  // the copied garage's inside, which the berths still name
    void say(void (*f)(uint32_t, uint32_t, uint32_t, uint32_t), uint32_t kind) const { f(kAll[at_].place, kind, who_, kind == hooks::kInGarage ? kGarageArea : kAll[at_].area); }
    void remember() const {
        char t[40];
        snprintf(t, sizeof(t), "%d %u", at_, who_);
        SetEnvironmentVariableA(kTold, t);
    }
    int at_ = -1;
    uint32_t who_ = 0;
    ULONGLONG next_ = 0;
};

void countBoats() {
    static owned::List all;
    static int had = -1;
    if (!owned::read(g_base, all)) return;
    int boats = 0;
    for (int i = 0; i < all.count; i++) boats += all.all[i].boat && !all.all[i].empty();
    if (boats != had) had = boats, game::logf("%d boats registered, of %d vehicles", boats, all.count);
}

}  // namespace

const char* supported() {
    return host::gameBuild() == kBuild ? where::look(host::gameBase()) : "this game build isn't supported (1.0.2.1 is needed)";
}

bool start() {
    HMODULE h = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&keepRows), &h)) return false;
    // What a save needs goes in here and not on the thread, which can come too late when the PC is busy.
    settings::load(h);
    upgrades::load(settings::folder().c_str());
    if (parqInstalled()) tables::withParq();
    g_base = host::gameBase();  // known: supported() has looked through the game's code
    lost_boats::start(g_base);
    if (const char* no = hooks::guard(g_base)) game::logf("the marinas may come too late for a save: %s", no);
    g_keeper = CreateThread(nullptr, 0, keepRows, h, 0, nullptr);
    if (!g_keeper) FreeLibrary(h);
    if (g_keeper) shop::start(), hoes::start(), signs::start(), upgrades::startSharing();
    return g_keeper != nullptr;
}

void stop() {
    g_stop = true;
    shop::stop(), hoes::stop(), upgrades::stopSharing();
    if (!g_keeper) return;
    WaitForSingleObject(g_keeper, 2000);
    CloseHandle(g_keeper);
    g_keeper = nullptr;
    host::unlink();
}

void script() {
    for (bool told = false; !g_ready; host::wait(0)) {
        family::keep();
        if (told || !g_off || !calls::exists(calls::player())) continue;
        told = true;
        host::notify(TR("The marinas are off. Boats moored there are lost if the game saves now. Close the game without saving; vise.log says why."));
    }
    if (!tables::placesIn()) tables::addPlaces();  // a hot reload in the middle of the game
    sale::HomeGate gate;
    AtMarinas at;
    at.goOn();
    bool owned[kCount] = {};
    bool noFlag[kCount] = {};
    int loads = hooks::loads(), had = -1;
    ULONGLONG look = 0, showAgain = 0;
    int shown = 0;
    for (;; host::wait(0)) {
        family::keep(), delivery::say(), made::busy();  // busy: finishes what nobody waits for any more
        const ULONGLONG now = GetTickCount64();
        if (static ULONGLONG nextUp = 0; now >= nextUp) nextUp = now + 500, upgrades::keep(), names::speak();  // the boat driven gets its upgrades
        upgrades::share();
        if (loads != hooks::loads()) {
            loads = hooks::loads(), had = -1, look = 0;
            for (bool& o : owned) o = false;
            for (bool& f : noFlag) f = false;
            menu::forget(), gate.saveLoaded(), at.saveLoaded(), dock::saveLoaded(), sky::saveLoaded(), blips::saveLoaded(), icons::saveLoaded(), shop::saveLoaded(), hoes::saveLoaded(), fuel::saveLoaded(), moor::saveLoaded(), signs::saveLoaded(), lost_boats::saveLoaded(), carried::saveLoaded();
        }
        const calls::Handle ped = calls::player();
        tables::keepPlaces();
        const bool playing = calls::exists(ped) && tables::placesIn();
        if (playing) at.letGo(ped), dock::left(), blips::frame(), dock::keepIcon(), sky::frame(ped), hooks::eye(calls::eye()), hoes::frame(g_base, ped);
        if (playing && gate.settled()) shop::frame(g_base, ped, owned), moor::frame(g_base, ped, owned), carried::frame(ped);  // not before it is certain what the player owns
        if (playing && gate.settled()) icons::keepShops();
        if (now < look) continue;
        look = now + 250;
        if (playing) {
            dock::giveOwner(ped);
            const calls::Vec p = calls::position(ped);
            hooks::tell({calls::inventoryOf(ped), p.x, p.y, p.z, dock::room(g_base, owned, sizes::Size::small).free > 0});
            hooks::tidy([](uint64_t a, uint64_t b) { return calls::exists({a, b}); });
            if (p.x != 0 || p.y != 0) signs::frame(p.x, p.y), at.look(ped, p, owned::whoOf(calls::inventoryOf(ped)), owned);
        }
        const int home = gate.ask(now, playing, playing ? homeOwned() : 0);
        const bool sure = gate.settled();
        shop::home(home);
        int has = 0;
        for (int g = 0; g < kCount; g++) {
            const bool before = owned[g];
            has += owned[g] = playing && owns(g);
            if (owned[g] && !before) names::got(g);
        }
        if (!playing) continue;
        if (shown < kCount && now >= showAgain) {  // one at a time: it takes a moment
            if (pictures::show(shown)) shown++;
            else showAgain = now + 30000;
        }
        countBoats();
        if (sure) upgrades::adopt(), lost_boats::frame(g_base, ped, owned, home, owns);
        if (sure) dock::late(g_base), dock::keepCar(g_base, calls::inventoryOf(ped), owned), dock::berthLeftOver(g_base, calls::inventoryOf(ped), owned), dock::knowAgain(ped), dock::oneOfEach(ped), dock::sendBack(ped, owned, shop::boat()), dock::keepFree(ped, owned);
        fuel::look(g_base, ped, calls::position(ped), !!shop::boat());
        // Lost: a save made without the mod drops them. The game keeps the note of one that was given, one that was bought is in the save's own list.
        // They can't be sold, so noted and not there = lost.
        unsigned lost = 0;
        if (sure && has < kCount) {
            uint32_t awards[kCount];
            bool noted[kCount];
            for (int g = 0; g < kCount; g++) awards[g] = kAll[g].award;
            lost = lost_boats::lostPlaces();
            if (::owned::received(g_base, awards, kCount, noted))
                for (int g = 0; g < kCount; g++) lost |= unsigned(noted[g]) << g;
            for (int g = 0; g < kCount; g++)
                if (owned[g]) lost &= ~(1u << g);
        }
        for (int g = 0; g < kCount; g++)
            if (sure && !menu::isDone(g) && (menu::wanted(g) || lost >> g & 1)) {  // for free, by the ini; sure: what is owned in this save is known
                if (!owned[g]) game::logf("%s %s: %s", kAll[g].name, lost >> g & 1 ? "was lost, given back" : "given", gifts::give(kAll[g].award, [&] { return owns(g); }) ? "yes" : "NO");
                menu::done(g);
            }
        if (sure && has != had) had = has, game::logf("%d of %d marinas owned, home %d reached", has, kCount, home);
#ifdef VGB_EDITOR  // a test build: every boat for a dollar, wherever the game sells it
        static bool cheap = false;
        if (sure && !cheap) {
            int n = 0;
            for (const boats::Kind& k : boats::kKinds) n += listing::setPriceOf(k.item, 1);
            game::logf("test build: %d kinds of boats cost $1, and each marina takes %d boats more", n, marinas::kSpare);
        }
        cheap = sure;
#endif
        static bool priced = false;  // once: what each boat costs and what registering it costs, from the game's price table
        if (sure && !priced) {
            priced = true;
            for (const boats::Kind& k : boats::kKinds) {
                uint32_t dollars = 0;
                uint32_t theirs = 0, stolen = 0;
                listing::sale(k.item, true, theirs), listing::sale(k.item, false, stolen);
                if (k.keeps && listing::price(k.item, dollars))
                    game::logf("boat %08X, %.1f m: $%u, registering $%u, sold for $%u, stolen $%u", k.item, k.length, dollars, sale::boatFee(dollars, static_cast<int>(k.size()), settings::now().registering), theirs, stolen);
            }
        }
        for (int g = 0; g < kCount; g++) {
            const bool forSale = home && sale::onSale(g, home);
            icons::keep(g, sale::iconFor(owned[g], forSale), owned[g] ? dock::freeIn(g_base, g) : -1);
            if (!sure || !(forSale || owned[g])) continue;
            if (listing::unlocked(g) < 0 && !noFlag[g]) {
                noFlag[g] = true;  // once for each save
                if (!listing::addFlag(g)) game::logf("%s can't be in the app: the game's table of flags is not as expected", kAll[g].name);
            }
            if (listing::unlocked(g) == 0) {
                listing::unlock(g);
                game::logf("%s is now in the app: %s", kAll[g].name, listing::unlocked(g) == 1 ? "yes" : "NO");
            }
        }
    }
}

}  // namespace marina

// VISE 1.0.0 and later call this as soon as the game is in memory, seconds before the plugins start, and one after the other in the order of their names: so the picture
// is there when vise-textures looks for it, right after this, also in the first start after installing. There is no log yet; what goes wrong is said when marina::start runs.
extern "C" __declspec(dllexport) void vise_plugin_start_early(const vise_target_image_info_v1* image) {
    if (image && image->coff_timestamp == marina::kBuild) signs::start();
}
