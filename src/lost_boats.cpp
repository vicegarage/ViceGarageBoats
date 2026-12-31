#include "lost_boats.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "dock.h"
#include "game.h"
#include "gifts.h"
#include "hooks.h"
#include "host.h"
#include "looks.h"
#include "lost_earlier.h"
#include "lost_follow.h"
#include "lost_plan.h"
#include "lost_texts.h"
#include "menu.h"
#include "owned.h"
#include "rows.h"
#include "sales.h"
#include "saves.h"
#include "settings.h"
#include "upgrades.h"

namespace lost_boats {
namespace {

using marinas::kAll;
using marinas::kCount;

constexpr const char* kNames[lost::kPieces] = {"ViceGarageBoats.list", "ViceGarageBoats.list2"};
constexpr const wchar_t* kFile = L"\\ViceGarageBoats boats (automatic).txt";

// ---- the script's ----
lost::Follow g_follow;
uint64_t g_generation = ~0ull;  // of the save the list was read from, VISE's number
bool g_known = false;           // VISE could read what the save has
std::string g_stored;           // what the next save gets now
std::vector<looks::Entry> g_looks;
struct Was { uint32_t key = 0, sum = 0; };
std::map<uint32_t, Was> g_was;  // by the boat's number: the look last read
ULONGLONG g_next = 0;
uint32_t g_turn = 0;
owned::List g_all;
bool g_tell = false;       // the player has not been told yet what is missing
ULONGLONG g_seesFrom = 0;  // since when the game can be seen: no loading screen, not dark
std::vector<looks::Kept> g_lists;  // the last ones, newest first
std::string g_noted;               // the list as last put among them
uint32_t g_since = 0;              // this play's own
bool g_had = false;                // the save had a list
bool g_hand = false;               // the save can't tell what is missing: the player picks a list
ULONGLONG g_asks = 0;              // since when VISE has had no answer about this save
std::vector<lost_earlier::Offer> g_offers;
sales::Watch g_sales;
bool g_again = false;  // the lists of the file are to be looked through anew
struct Bringing { bool on = false; lost::List list; uint8_t marinasLost = 0; int boats = 0, marinas = 0, failed = 0; ULONGLONG until = 0; std::vector<uint32_t> tried; } g_bring;

// ---- shared with the mod's own thread ----
SRWLOCK g_lock = SRWLOCK_INIT;
std::vector<looks::Entry> g_read;  // what the file had
std::vector<looks::Kept> g_readLists;
std::vector<looks::Entry> g_write; // what it is to have
std::vector<looks::Kept> g_writeLists;
std::atomic<bool> g_isRead{false}, g_taken{false}, g_toWrite{false};

uint32_t clock() {
    FILETIME t;
    GetSystemTimeAsFileTime(&t);
    return static_cast<uint32_t>((static_cast<uint64_t>(t.dwHighDateTime) << 32 | t.dwLowDateTime) / 10000000 - 11644473600ull);
}
std::string nameOf(uint32_t item) {  // in the game's language
    alignas(16) char t[256] = {};
    host::native(0x5649534554584C47ull, {item, reinterpret_cast<uint64_t>(t), sizeof(t)});  // VISE::_GET_TEXT_LABEL
    t[sizeof(t) - 1] = 0;
    return t[0] ? t : TR("Boat");
}

// Whether another save was loaded: its list.
bool sync() {
    const vise_gameui_api_v1* api = saves::api();
    if (!api) return false;
    static char bytes[lost::kPieces * lost::kPiece];
    uint64_t generation[lost::kPieces] = {};
    size_t n = 0;
    bool known = true;
    for (size_t i = 0; i < lost::kPieces; i++) {
        uint32_t size = 0;
        int32_t present = 0;
        if (api->save_data_get(api->ctx, kNames[i], &generation[i], bytes + n, static_cast<uint32_t>(lost::kPiece), &size, &present) != VISE_OK || generation[i] != generation[0]) return false;
        known &= present >= 0;
        if (present > 0) n += size;
    }
    if (generation[0] == g_generation) return true;
    g_generation = generation[0], g_known = known, g_stored.clear(), g_bring = {}, g_tell = false;
    lost::List l;
    const lost::Got got = known ? lost::unpack(bytes, n, l) : lost::Got::nothing;
    g_follow.loaded(got, l);
    g_hand = got == lost::Got::broken, g_had = got == lost::Got::good;
    if (got == lost::Got::good) game::logf("this save's list has %d boats", static_cast<int>(l.things.size()));
    else if (got != lost::Got::nothing || !known) game::logf(!known ? "this save's list of boats was not read: it stays as it is" : got == lost::Got::newer ? "this save's list of boats is from a newer version: it stays as it is" : "this save's list of boats is damaged: a new one is begun");
    return true;
}
void store() {
    const vise_gameui_api_v1* api = saves::api();
    if (!api || !g_known || !g_follow.settled() || !g_follow.writable()) return;
    const std::string all = lost::pack(g_follow.list());
    if (all == g_stored) return;
    for (size_t i = 0; i < lost::kPieces; i++) {
        const size_t from = std::min(i * lost::kPiece, all.size()), size = std::min(all.size() - from, lost::kPiece);
        if (api->save_data_set(api->ctx, kNames[i], g_generation, all.data() + from, static_cast<uint32_t>(size)) != VISE_OK) return;  // while a save is read: later again
    }
    g_stored = all;
}

// The checksum of the boat's look. Read when it is new, else each boat in turn, as it takes going through all of the game's looks.
uint32_t lookSum(uint8_t* base, const owned::Vehicle& v, bool now, bool& changed) {
    Was& w = g_was[v.number];
    if (w.key == v.look && !now) return w.sum;
    looks::Entry e;
    if (!looks::read(base, v.look, e.look)) return w.key == v.look ? w.sum : 0;
    w = {v.look, looks::sumOf(e.look)};
    e.number = v.number, e.key = v.look, e.seen = clock(), e.name = nameOf(v.key);
    changed |= looks::note(g_looks, std::move(e));
    return w.sum;
}
int slotOf(uint32_t name) {
    for (int i = 0; i < marinas::kBerths; i++)
        if (marinas::berthName(i) == name) return i;
    return -1;
}

void writeFile() {  // the text is made on the mod's own thread
    std::vector<looks::Entry> all = g_looks;
    std::vector<looks::Kept> lists = g_lists;
    AcquireSRWLockExclusive(&g_lock);
    g_write.swap(all), g_writeLists.swap(lists), g_toWrite = true;
    ReleaseSRWLockExclusive(&g_lock);
}
bool look(uint8_t* base, const bool (&owned)[kCount], int home, lost::Seen& s) {
    if (!owned::read(base, g_all)) return false;
    int boats = 0;
    bool changed = false;
    for (int i = 0; i < g_all.count; i++) {
        const owned::Vehicle& v = g_all.all[i];
        if (v.empty()) continue;
        if (!v.boat || !v.look) {
            // A save without the mods loses the cars in ViceGarage's lots (7647A5..) and the aircraft at the hangars (7647C5..) together with the boats: they can't tell whose list it is.
            if (v.number) (v.boat || !v.look || v.garage >> 8 == 0x7647A5 || v.garage >> 8 == 0x7647C5 ? s.known : s.others).push_back(v.number);
            continue;
        }
        if (v.number && std::any_of(s.things.begin(), s.things.end(), [&](const lost::Thing& t) { return t.number == v.number; })) continue;  // two with one number: the first counts
        const int marina = marinas::byItem(v.garage);
        lost::Thing t;
        t.number = v.number, t.model = v.key, t.place = marina >= 0 ? v.garage : 0, t.space = marina >= 0 ? slotOf(v.slot) : -1;
        if (v.number) t.look = lookSum(base, v, static_cast<uint32_t>(boats) == g_turn, changed);
        s.things.push_back(t), boats++;
    }
    g_turn = boats ? (g_turn + 1) % boats : 0;
    for (int g = 0; g < kCount; g++) s.owned |= static_cast<uint8_t>(owned[g] << g);
    s.homes = static_cast<uint8_t>(home);
    if (changed) writeFile();
    return true;
}

// Whether the player has seen the game for a while. A message during the loading screen is gone before anybody can read it.
bool seen(ULONGLONG now) {
    const auto is = [](uint64_t native) { return (host::native(native, {}) & 0xFF) != 0; };
    if (is(0x6F9A64F38E2B40A7ull) || !is(0x0430B50DC8065BD9ull)) g_seesFrom = 0;  // GET_IS_LOADING_SCREEN_ACTIVE, IS_SCREEN_FADED_IN
    else if (!g_seesFrom) g_seesFrom = now;
    return g_seesFrom && now - g_seesFrom >= (GetModuleHandleW(L"ViceGarage.asi") ? 17000u : 3000u);  // the cars' message comes first, 8 s long
}

const looks::Entry* entryOf(const lost::Thing& t) {
    const boats::Kind* k = boats::byItem(t.model);
    return looks::ready() && k && k->keeps && k->size() != sizes::Size::none ? looks::find(g_looks, t.number, t.look) : nullptr;
}
lost_texts::Count count() {
    lost_texts::Count c;
    if (!g_follow.settled()) return c;
    for (const lost::Thing& t : g_follow.list().things) {
        if (!t.missing) continue;
        if (entryOf(t)) c.boats++, c.names.push_back(nameOf(t.model));
        else c.unknown++;
    }
    for (int g = 0; g < kCount; g++)
        if (g_follow.lostOwned() >> g & 1) c.marinas++, c.names.push_back(kAll[g].name);
    return c;
}

std::string dateOf(uint32_t when) {
    constexpr const char* kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const uint64_t t = (when + 11644473600ull) * 10000000;
    const FILETIME f{static_cast<DWORD>(t), static_cast<DWORD>(t >> 32)};
    SYSTEMTIME u, s;
    char b[40] = "";
    if (FileTimeToSystemTime(&f, &u) && SystemTimeToTzSpecificLocalTime(nullptr, &u, &s))
        snprintf(b, sizeof(b), "%d %s %d, %02d:%02d", s.wDay, kMonths[(s.wMonth + 11) % 12], s.wYear, s.wHour, s.wMinute);
    return b;
}
std::string withCommas(uint64_t n) {
    std::string t = std::to_string(n);
    for (int i = static_cast<int>(t.size()) - 3; i > 0; i -= 3) t.insert(i, ",");
    return t;
}
// The list as it is now goes into the file too.
void noteList(uint8_t* base, const std::vector<uint32_t>& numbers) {
    if (!g_follow.settled()) return;
    const std::string all = lost::pack(g_follow.list());
    if (all == g_noted) return;
    if (!g_since || !lost_earlier::sameStory(g_noted, numbers)) g_since = clock();
    static owned::Money money;
    looks::note(g_lists, {g_since, clock(), owned::money(base, money) ? money.dollars : 0, all});
    g_noted = all;
    writeFile();
}
// What the player sold is not offered from the older lists either.
void strikeSold(uint8_t* base, uint64_t now, const std::vector<uint32_t>& numbers) {
    bool changed = false;
    for (const uint32_t n : g_sales.look(now, numbers)) {
        if (owned::exists(looks::pool(base), n)) continue;
        for (size_t i = g_lists.size(); i-- > 0;) {
            bool gone = false;
            if (!sales::strike(g_lists[i].list, n, gone)) continue;
            changed = true;
            if (gone) g_lists.erase(g_lists.begin() + i);
        }
    }
    if (changed) g_again = true, writeFile();
}
// The lists of the file that this save could have its boats back from.
void findEarlier(const std::vector<uint32_t>& numbers, const lost::Seen& s) {
    static std::vector<uint32_t> was;  // only when there is something new: it goes through all lists and looks
    std::vector<uint32_t> is = numbers;
    is.insert(is.end(), {s.owned, s.homes, g_hand, g_follow.settled(), g_since, static_cast<uint32_t>(g_looks.size()), static_cast<uint32_t>(g_lists.size()), g_lists.empty() ? 0 : g_lists[0].when});
    if (is == was && !g_again) return;
    was = std::move(is), g_again = false, g_offers.clear();
    std::vector<menu::Earlier> rows;
    // Also when this save has a good list of its own: a save made while the mod was not loaded has lost the boats and their list, and the next save has a new
    // list of the few that are left (B-135, as in ViceGarage). Only lists with something this save does not have are offered.
    if (g_follow.settled())
        for (lost_earlier::Offer& o : lost_earlier::offers(g_lists, numbers, s.owned, s.homes, g_since, g_hand)) {
            menu::Earlier e;
            for (const lost::Thing& t : o.list.things) {
                if (!t.missing) continue;
                if (entryOf(t)) e.missing.boats++, e.missing.names.push_back(nameOf(t.model));
                else e.missing.unknown++;
            }
            for (int g = 0; g < kCount; g++)
                if (o.marinas >> g & 1) e.missing.marinas++, e.missing.names.push_back(kAll[g].name);
            if (!e.missing.can()) continue;
            e.when = o.when, e.state = words::filled(TR("From {date}, ${money}"), {{"date", dateOf(o.when).c_str()}, {"money", withCommas(o.dollars).c_str()}});
            rows.push_back(std::move(e)), g_offers.push_back(std::move(o));
        }
    if (!rows.empty()) game::logf("the file has %d lists with boats or marinas that this save does not have", static_cast<int>(rows.size()));
    menu::earlier(rows);
}

void done(int noBerth) {
    const std::string t = lost_texts::done(g_bring.boats, g_bring.marinas, noBerth, g_bring.failed);
    game::logf("%s", t.c_str()), host::subtitle(t.c_str());
    g_bring = {}, g_next = 0, g_again = true, menu::asked();  // a press while it was done counts for nothing
}
// One marina or one boat. Each takes some frames.
void bring(uint8_t* base, const calls::Handle& ped, bool (*owns)(int)) {
    const uint32_t inventory = calls::inventoryOf(ped);
    const int loads = hooks::loads();
    for (int g = 0; g < kCount; g++) {
        if (!(g_bring.marinasLost >> g & 1) || owns(g) || std::count(g_bring.tried.begin(), g_bring.tried.end(), kAll[g].item)) continue;
        g_bring.tried.push_back(kAll[g].item);
        const bool ok = gifts::give(kAll[g].award, [&] { return owns(g); });
        game::logf("%s %s", kAll[g].name, ok ? "is back" : "could not be given back");
        g_bring.marinas += ok, g_bring.until = GetTickCount64() + 5000;
        return;
    }
    // What there is right now.
    lost_plan::Taken taken;
    uint8_t owned = 0;
    static owned::Holder h;
    for (int g = 0; g < kCount; g++) {
        if (!owns(g)) continue;
        if (!owned::holderOf(base, kAll[g].item, h)) {
            if (GetTickCount64() < g_bring.until) return;  // a marina just given gets its berths a moment later
            continue;
        }
        owned |= 1 << g;
        for (int i = 0; i < marinas::kBerths; i++) taken.at[g][i] = std::count(h.taken, h.taken + h.count, marinas::berthName(i)) != 0;
    }
    lost::List l = g_bring.list;
    std::vector<int> left;
    for (size_t i = 0; i < l.things.size(); i++)
        if (l.things[i].missing && entryOf(l.things[i]) && !std::count(g_bring.tried.begin(), g_bring.tried.end(), l.things[i].number)) left.push_back(static_cast<int>(i));
    l.owned = owned;  // marinas that could not be given back are no place
    const lost_plan::Plan p = lost_plan::plan(l, left, owned, taken);
    if (p.puts.empty()) return done(p.noBerth);
    const lost_plan::Put& put = p.puts[0];
    const lost::Thing& t = l.things[put.thing];
    const looks::Entry e = *entryOf(t);
    g_bring.tried.push_back(t.number);
    if (owned::exists(looks::pool(base), t.number)) return game::logf("boat %08X (%08X) is somewhere already, or that can't be told: not made again", t.model, t.number), void(g_bring.failed++);
    const uint32_t key = looks::make(base, e.look, e.key);  // first: a boat without a look would be left over as one that is none
    const bool ok = key && dock::bringBack(base, inventory, *boats::byItem(t.model), t.number, key, put.marina, put.slot);
    if (hooks::loads() != loads) return void(g_bring = {});
    if (ok && key != e.key)
        if (const upgrades::Boat work = upgrades::of(e.key); work.any()) upgrades::set(key, work);
    game::logf("boat %08X (%08X) %s %s, berth %d", t.model, t.number, ok ? "is back at" : "could not be brought back to", kAll[put.marina].name, put.slot);
    (ok ? g_bring.boats : g_bring.failed)++;
}

}  // namespace

unsigned lostPlaces() { return g_follow.settled() ? g_follow.lostOwned() : 0; }
void start(const uint8_t* image) {
    looks::start(image);
    if (!saves::api()) return game::logf("no list of the boats is kept: this VISE has no data of mods in saves");
    sync();
}

void disk() {
    if (!g_isRead) {
        std::string text;
        FILE* f = nullptr;
        const std::wstring file = settings::folder() + kFile;
        const bool there = !_wfopen_s(&f, file.c_str(), L"rb") && f;
        if (!there && GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES) {  // another program has it: nothing may be written over it
            static ULONGLONG told = 0;
            if (!told) told = 1, game::logf("the file with the boats' looks can't be read now: missing boats wait for it");
            return;
        }
        if (there) {
            char b[4096];
            for (size_t n; (n = fread(b, 1, sizeof(b), f)) > 0 && text.size() < 64u << 20;) text.append(b, n);
            fclose(f);
        }
        std::vector<looks::Entry> all;
        std::vector<looks::Kept> lists;
        const bool good = !there || looks::read(text, all, &lists);
        if (!good) MoveFileExW(file.c_str(), (file + L".before").c_str(), MOVEFILE_REPLACE_EXISTING);
        if (there) game::logf(good ? "the looks of %d boats are in the file" : "the file with the boats' looks is damaged: it is set aside, and a new one is begun", static_cast<int>(all.size()));
        AcquireSRWLockExclusive(&g_lock);
        g_read = std::move(all), g_readLists = std::move(lists);
        ReleaseSRWLockExclusive(&g_lock);
        g_isRead = true;
    }
    static ULONGLONG next = 0;
    const ULONGLONG now = GetTickCount64();
    if (!g_toWrite || now < next) return;
    next = now + 2000;
    AcquireSRWLockExclusive(&g_lock);
    const std::vector<looks::Entry> all = std::move(g_write);
    const std::vector<looks::Kept> lists = std::move(g_writeLists);
    g_toWrite = false;
    ReleaseSRWLockExclusive(&g_lock);
    const std::string text = looks::write(all, lists);
    const std::wstring file = settings::folder() + kFile, fresh = file + L".new";
    FILE* f = nullptr;
    bool ok = !_wfopen_s(&f, fresh.c_str(), L"wb") && f;
    if (ok) ok = fwrite(text.data(), 1, text.size(), f) == text.size(), ok = !fclose(f) && ok;
    if (ok && MoveFileExW(fresh.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING)) return;
    static bool told = false;
    if (!told) told = true, game::logf("the boats' looks could not be written to their file: tried again");
    AcquireSRWLockExclusive(&g_lock);
    if (!g_toWrite) g_write = all, g_writeLists = lists, g_toWrite = true;  // unless there is something newer by now
    ReleaseSRWLockExclusive(&g_lock);
}

void changed() { g_next = 0; }

void saveLoaded() { g_sales.saveLoaded(), g_next = 0, g_bring = {}, g_tell = false, g_seesFrom = 0, g_was.clear(), g_hand = g_had = false, g_asks = 0, g_since = 0, g_noted.clear(), g_offers.clear(), g_generation = ~0ull, g_again = true, menu::missing({}, false), menu::earlier({}); }

void frame(uint8_t* base, const calls::Handle& ped, const bool (&owned)[kCount], int home, bool (*owns)(int)) {
    if (!g_isRead) return;
    if (!g_taken) {
        AcquireSRWLockExclusive(&g_lock);
        g_looks = std::move(g_read), g_lists = std::move(g_readLists);
        ReleaseSRWLockExclusive(&g_lock);
        g_taken = true;
    }
    if (g_bring.on) return bring(base, ped, owns);
    const ULONGLONG now = GetTickCount64();
    const menu::Ask asked = menu::asked();
    if (asked.what == menu::What::none && now < g_next) return;
    g_next = now + 500;
    lost::Seen s;
    if (sync()) {
        g_asks = 0;
    } else {  // in Tequila's native mode it never answers
        if (!g_asks) g_asks = now;
        if (now - g_asks < 10000) return;
        if (!g_hand) g_hand = true, g_known = false, g_generation = ~0ull, g_follow.loaded(lost::Got::nothing, {}), game::logf("VISE can't keep the list of the boats in this save: the last ones are in the file, to pick from");
    }
    if (!look(base, owned, home, s)) return;
    std::vector<uint32_t> numbers = s.others;
    numbers.insert(numbers.end(), s.known.begin(), s.known.end());
    for (const lost::Thing& t : s.things) numbers.push_back(t.number);
    if (g_follow.see(now, s) == lost::Follow::Say::missing) g_tell = true;
    lost_texts::Count c = count();
    if (!c.any()) g_tell = false;
    if (g_tell && seen(now)) {
        g_tell = false;
        const std::string t = lost_texts::message(c);
        game::logf("%s", t.c_str()), host::notify(t.c_str());
    }
    if (asked.what == menu::What::forget && c.any()) g_follow.forget(), c = {}, game::logf("the missing boats and marinas are forgotten");
    if (asked.what == menu::What::bring && c.can()) g_bring.on = true, g_bring.list = g_follow.list(), g_bring.marinasLost = g_follow.lostOwned(), game::logf("%s", lost_texts::label(c, lost_texts::english).c_str());
    if (asked.what == menu::What::earlier)
        for (const lost_earlier::Offer& o : g_offers)
            if (o.when == asked.when) g_bring.on = true, g_bring.list = o.list, g_bring.marinasLost = o.marinas, game::logf("bringing back what is missing, from the list of %s", dateOf(o.when).c_str());
    if (g_follow.settled() && g_follow.fit() == lost::Fit::unsure && g_had) g_hand = true;
    menu::missing(c, g_bring.on);
    store();
    if (!g_bring.on) noteList(base, numbers), strikeSold(base, now, numbers), findEarlier(numbers, s);
    else menu::earlier({});
}

}  // namespace lost_boats
