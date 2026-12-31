#include "dock.h"
#include "blips.h"

#include <windows.h>

#include <cmath>

#include "game.h"
#include "gifts.h"
#include "hooks.h"
#include "listing.h"
#include "owned.h"
#include "rows.h"
#include "sale.h"
#include "settings.h"
#include "sky.h"

namespace dock {
void setOut(uint32_t look);
namespace {

using marinas::kAll;
using marinas::kCount;

using sizes::Size;
constexpr float kDegree = 0.01745329252f;

struct Berths { int free = 0, all = 0, marina = -1; uint32_t slot = 0; owned::Holder holder; };
// The berths in the player's marinas for a boat of that size, and a free one: the smallest it fits in, in the marina nearest to that place.
Berths berths(uint8_t* base, float x, float y, const bool (&owned)[kCount], Size size) {
    static owned::Holder h;
    Berths b;
    float least = 1e9f;
    Size best = Size::none;
    if (size == Size::none) return b;
    for (int g = 0; g < kCount; g++) {
        if (!owned[g] || !owned::holderOf(base, kAll[g].item, h)) continue;
        const float d = std::hypot(kAll[g].at.x - x, kAll[g].at.y - y);
        for (int i = 0; i < kAll[g].count + marinas::kSpare; i++) {
            const bool real = i < kAll[g].count;
            const Size s = real ? kAll[g].berths[i].size : Size::none;  // a spare one is the last to be chosen
            if (s < size) continue;
            b.all++;
            const uint32_t slot = marinas::berthName(real ? marinas::slotOf(kAll[g], i) : marinas::kBerths + i - kAll[g].count);
            bool taken = false;
            for (int t = 0; t < h.count; t++) taken |= h.taken[t] == slot;
            if (taken) continue;
            b.free++;
            if (s < best || (s == best && d < least)) best = s, least = d, b.marina = g, b.slot = slot, b.holder = h;
        }
    }
    return b;
}

Size sizeOf(uint32_t item) {
    const boats::Kind* k = boats::byItem(item);
    return k ? k->size() : Size::none;
}
// Whether a boat is where it can lie: in a berth its marina has, and one big enough. (An older version of this mod had other berths.)
bool inBerth(const owned::Vehicle& v) {
    const int g = marinas::byItem(v.garage);
    for (int i = 0; g >= 0 && i < kAll[g].count; i++)
        if (marinas::berthName(marinas::slotOf(kAll[g], i)) == v.slot) return kAll[g].berths[i].size >= sizeOf(v.key);
    return g >= 0 && marinas::isSpare(v.slot);
}

// What the game writes itself into the item of a vehicle that is put away.
void write(uint8_t* item, int at, uint32_t v) { rows::copy(item + at, &v, 4); }
void setAway(uint8_t* item, uint32_t space, uint32_t garage) { write(item, 0x44, 0), write(item, 0x54, space), write(item, 0x58, 0), write(item, 0x6C, 0x20), write(item, 0x70, garage); }

owned::List g_all;
const owned::Vehicle* find(uint8_t* base, uint32_t lo, uint32_t hi) { return owned::read(base, g_all) ? g_all.byId(lo, hi) : nullptr; }

// Buys the boat for the fee: its price is that for as long as this takes. The game has a price for registering as well, but takes that only
// from its own shops.
bool pay(uint32_t inventory, const owned::Money& money, uint32_t item, uint32_t price, uint32_t fee, const owned::Holder& into, uint32_t slot) {
    if (!listing::setPriceOf(item, fee)) return game::logf("%08X has no price", item), false;
    const bool bought = gifts::buy(inventory, money, item, fee, into.idLo, into.idHi, slot);
    listing::setPriceOf(item, price);
    return bought;
}

// A boat that is not in a marina gets a berth.
bool toBerth(uint8_t* base, const owned::Vehicle was, uint32_t inventory, const bool (&owned)[kCount]) {
    const Berths b = berths(base, 0, 0, owned, sizeOf(was.key));
    if (b.marina < 0 || !gifts::move(inventory, was.idLo, was.idHi, b.holder.idLo, b.holder.idHi, b.slot)) return false;
    if (const owned::Vehicle* w = find(base, was.idLo, was.idHi)) setAway(w->item, b.slot, kAll[b.marina].item);
    return true;
}

// A boat just bought: there, but without a look or a number yet. Null: it does not come.
const owned::Vehicle* arrived(uint8_t* base, uint32_t item, uint32_t slot) {
    uint32_t lo = 0, hi = 0;
    for (const ULONGLONG end = GetTickCount64() + 2000; !lo && GetTickCount64() < end; host::wait(0))
        if (owned::read(base, g_all))
            for (int i = 0; i < g_all.count; i++)
                if (const owned::Vehicle& v = g_all.all[i]; v.key == item && v.slot == slot && !v.look) lo = v.idLo, hi = v.idHi;
    return find(base, lo, hi);
}
void fillIn(const owned::Vehicle& v, uint32_t number, uint32_t look, uint32_t slot, uint32_t garage) {
    const uint8_t one = 1;
    write(v.item, 0x5C, number), write(v.item, 0x68, look), rows::copy(v.item + 0x80, &one, 1);
    setAway(v.item, slot, garage);
}

// Paid for, but its record has not come in time: it is written as soon as it does. Without that it had no look, blocked its berth and nobody saw it.
struct Late { uint32_t item = 0, number = 0, look = 0, slot = 0, garage = 0; ULONGLONG until = 0; };
Late g_late[4];
bool later(const Late& l) {
    for (Late& x : g_late)
        if (!x.item) return x = l, x.until = GetTickCount64() + 120000, true;
    return false;
}

// Registers the boat straight into a berth. It never becomes the vehicle the character uses: that stays the car it was.
bool into(uint8_t* base, const calls::Handle& boat, const boats::Kind& kind, uint32_t inventory, uint32_t price, uint32_t fee, const bool (&owned)[kCount]) {
    const calls::Vec p = calls::position(boat);
    const Berths b = berths(base, p.x, p.y, owned, kind.size());
    owned::Money money;
    if (b.marina < 0) return game::logf("no berth is free for a boat of that size"), false;
    if (!owned::money(base, money) || money.dollars < fee) return game::logf("not enough money for the fee of $%u", fee), false;
    const uint32_t look = static_cast<uint32_t>(host::native(0xB06B500DCD937238ull, {boat.a, boat.b, 0}));  // the game keeps how it looks
    if (!look) return game::logf("the game did not keep the boat's look"), false;
    if (!pay(inventory, money, kind.item, price, fee, b.holder, b.slot)) return false;
    // Paid for: from here on it is the player's whatever happens.
    const owned::Vehicle* v = arrived(base, kind.item, b.slot);
    const uint32_t number = static_cast<uint32_t>(GetTickCount64()) * 0x9E3779B1u | 1;
    if (v) fillIn(*v, number, look, b.slot, kAll[b.marina].item);
    else game::logf("the boat was bought but is not there yet: %s", later({kind.item, number, look, b.slot, kAll[b.marina].item}) ? "waiting for it" : "too many wait");
    hooks::own(boat.a, boat.b, look);
    setOut(look);  // the one out now: else the one out before is kept and this one is sent to its berth (seen 2026-12-21)
    host::native(0x562E51A9867EED7Dull, {boat.a, boat.b});  // SET_VEHICLE_FIXED, as a pay and spray does
    game::logf("%08X is registered for $%u and has a berth at %s", kind.item, fee, kAll[b.marina].name);
    return true;
}

// The car each character used last, to be given back when the game puts a boat in its place.
struct Car { uint32_t lo = 0, hi = 0, state = 0; };
Car g_car[2];

}  // namespace

// Another item of the game for the same model that can be registered: the game has two of some boats (Skivvy, Airgator, Lure Predator) and
// refuses to sell the first of them (status 6, seen 2026-12-21), so registering falls back to the other.
const boats::Kind* sameModel(const boats::Kind& k) {
    const uint64_t model = host::native(0x745232A5EAF4CDBFull, {k.model});
    for (const boats::Kind& o : boats::kKinds)
        if (&o != &k && o.keeps && o.item != k.item && host::native(0x745232A5EAF4CDBFull, {o.model}) == model) return &o;
    return nullptr;
}

// The kind of boat a vehicle is: the game gives 64-bit models, and makes them from the 32-bit ones its items have.
const boats::Kind* kindOf(const calls::Handle& v) {
    static uint64_t models[boats::kCount];
    const uint64_t model = host::native(0x6DEF2C9A2589560Cull, {v.a, v.b});  // GET_ENTITY_MODEL
    const boats::Kind* found = nullptr;
    for (int i = 0; model && i < boats::kCount; i++) {
        if (!models[i]) models[i] = host::native(0x745232A5EAF4CDBFull, {boats::kKinds[i].model});
        if (models[i] == model && (!found || !found->keeps)) found = &boats::kKinds[i];
    }
    return found;
}
bool isBoat(const calls::Handle& v) { return kindOf(v) != nullptr; }
bool isMine(const calls::Handle& v) { return v && hooks::isOwn(v.a, v.b); }
// Whose it is, to the game. Its garage script tells it for every vehicle of the player's that it puts out (recorded 2026-12-24, script 5B5EEFFE), so a car
// from the car delivery app has an owner. A boat has none until told, in its berth or brought: being on its deck was trespassing, and a witness brought a star (B-029).
void giveOwner(const calls::Handle& ped, const calls::Handle& vehicle) {
    struct alignas(16) Owner { uint64_t none = 0, a, b; uint32_t kind = 1, flags = 2, rest[8] = {}; } owner{0, ped.a, ped.b};
    static_assert(sizeof(Owner) == 64);
    host::native(0x0E710EB3F36CCAC4ull, {vehicle.a, vehicle.b, reinterpret_cast<uint64_t>(&owner)});  // _SET_ENTITY_OWNER
}
void giveOwner(const calls::Handle& ped) {
    static hooks::Twin told[64];
    hooks::Twin v;
    uint32_t look = 0;
    for (int i = 0; hooks::made(i, v, look); i++) {
        if (!v.a || !calls::exists({v.a, v.b})) continue;
        const bool before = v.a == told[i].a && v.b == told[i].b;
        // Now and then the owner is gone when the player has sat down at the wheel (3 of 11 times), as the garage script takes the boat for the player's.
        alignas(16) uint64_t has[32] = {};
        if (before && (host::native(0x2C729AAE36200A80ull, {v.a, v.b, reinterpret_cast<uint64_t>(has)}) & 0xFF)) continue;  // _GET_ENTITY_MOST_RECENT_OWNER_DATA
        giveOwner(ped, {v.a, v.b});
        told[i] = v;
        game::logf("boat %08X is the player's property%s", look, before ? " again" : "");
    }
}
static uint32_t g_out = 0;  // the look of the boat that is out
constexpr uint32_t kStoredAs = 0x45EEBD7D;
struct Number { calls::Handle boat; uint64_t is = 0; ULONGLONG back = 0; };
static Number g_number;
// Which boat is out is kept where the next copy of the mod finds it after a hot reload.
constexpr const char* kOutKept = "ViceGarageBoats-out";
void setOut(uint32_t look) {
    if (look == g_out) return;
    g_out = look;
    char t[16];
    snprintf(t, sizeof(t), "%X", look);
    SetEnvironmentVariableA(kOutKept, look ? t : nullptr);
}
void recallOut() {
    char t[16];
    if (GetEnvironmentVariableA(kOutKept, t, sizeof(t))) g_out = strtoul(t, nullptr, 16);
}
void saveLoaded() {
    g_number = {}, setOut(0), g_car[0] = g_car[1] = {};
    for (Late& l : g_late) l = {};
}
void late(uint8_t* base) {
    for (Late& l : g_late) {
        if (!l.item) continue;
        if (GetTickCount64() > l.until) { game::logf("%08X never came", l.look), l = {}; continue; }
        if (!owned::read(base, g_all)) return;
        for (int i = 0; i < g_all.count; i++)
            if (const owned::Vehicle& v = g_all.all[i]; v.key == l.item && v.slot == l.slot && !v.look) {
                fillIn(v, l.number, l.look, l.slot, l.garage), game::logf("%08X has come late", l.look), l = {};
                break;
            }
    }
}

// When the game hears that the player leaves a garage, it looks up which stored vehicle the one they sit in is, by a number it has put on it, and makes
// that the vehicle in use. A boat is never that (the user's rule), so its number is off while the game looks (recorded 2026-12-21: within 0.1 s).
void leaving(const calls::Handle& ped) {
    const calls::Handle in = calls::vehicleOf(ped);
    if (!isMine(in) || g_number.back || !(host::native(0xCB9B2320262E3240ull, {in.a, in.b, kStoredAs}) & 0xFF)) return;  // DECOR_EXIST_ON
    const uint64_t is = host::native(0x889D0264BB249D8Dull, {in.a, in.b, kStoredAs});  // DECOR_GET_INT
    host::native(0x85F775E2D4580A78ull, {in.a, in.b, kStoredAs});  // DECOR_REMOVE
    const bool off = !(host::native(0xCB9B2320262E3240ull, {in.a, in.b, kStoredAs}) & 0xFF);
    g_number = {in, is, GetTickCount64() + 3000};
    game::logf("the player drives boat %08X out: its number is %s", hooks::lookOf(in.a, in.b), off ? "off for a moment" : "STILL ON");
}
void left() {
    if (!g_number.back || GetTickCount64() < g_number.back) return;
    if (calls::exists(g_number.boat)) host::native(0xAD59F6F01770B280ull, {g_number.boat.a, g_number.boat.b, kStoredAs, g_number.is});  // DECOR_SET_INT
    g_number = {};
}

// Should a boat be the vehicle in use all the same, its record goes back to a berth, and the car is in use again.
void keepCar(uint8_t* base, uint32_t inventory, const bool (&owned)[kCount]) {
    static ULONGLONG since = 0, again = 0;
    const ULONGLONG t = GetTickCount64();
    const uint32_t who = owned::whoOf(inventory);
    if (!who || t < again || !owned::read(base, g_all)) return;
    Car& car = g_car[inventory == 0xC0000003];
    const owned::Vehicle* v = g_all.inUse(who);
    if (!v || !v->boat) {
        if (v) car = {v->idLo, v->idHi, v->state};
        return void(since = 0);
    }
    if (!since) return void(since = t);
    if (t - since < 1500) return;  // the game may be in the middle of changing places
    since = 0, again = t + 5000;
    if (!toBerth(base, *v, inventory, owned)) return void((again = t + 60000, game::logf("a boat is in use and no berth is free for it")));
    const owned::Vehicle* c = car.lo ? find(base, car.lo, car.hi) : nullptr;
    owned::Holder use;
    const uint32_t slot = c && owned::holderOf(base, owned::In::use, use) ? owned::freeSlot(owned::In::use, use) : 0;
    if (!slot || !gifts::move(inventory, car.lo, car.hi, use.idLo, use.idHi, slot)) return game::logf("the boat has its berth again; the car before it is %s", c ? "NOT in use again" : "not known");
    if ((c = find(base, car.lo, car.hi))) write(c->item, 0x54, 0), write(c->item, 0x58, who), write(c->item, 0x6C, car.state), write(c->item, 0x70, 0);
    game::logf("the boat has its berth again, and your car is the one in use");
}

void takeAway(const calls::Handle& boat) {
    hooks::disown(boat.a, boat.b);
    host::native(0xF7D1A79123E63D77ull, {boat.a, boat.b, 1, 1});  // SET_ENTITY_AS_MISSION_ENTITY: only such a one can be deleted by a script
    alignas(16) uint64_t handle[2] = {boat.a, boat.b};
    host::native(0x73B58F071DF56F62ull, {reinterpret_cast<uint64_t>(handle)});  // DELETE_VEHICLE
    host::wait(0);
    if (!calls::exists(boat)) return;
    const calls::Vec p = calls::position(boat), me = calls::position(calls::player());
    if (std::hypot(p.x - me.x, p.y - me.y) < 6 && std::fabs(p.z - me.z) < 6) return game::logf("a boat could not be taken away: the player is on it");  // would go down with it
    // far off and deep down, where the game clears it away by itself
    host::native(0x53E25C7ADC65CCAEull, {boat.a, boat.b, calls::two(p.x + 3000, p.y - 3000), calls::bits(-150), 0, 0, 0, 0});  // SET_ENTITY_COORDS_NO_OFFSET
    alignas(16) uint64_t left[2] = {boat.a, boat.b};
    host::native(0xBE729DC69D64058Bull, {reinterpret_cast<uint64_t>(left)});  // SET_VEHICLE_AS_NO_LONGER_NEEDED
}

// As with the cars of the delivery app: the boat that was ordered, registered or got into last is out, any other is back in its berth. The
// berth is still its own, so it only has to go, and the game puts it there when the player comes to the marina.
void out(uint32_t look) { setOut(look); }
uint32_t outLook() { return g_out; }
void sendBack(const calls::Handle& ped, const bool (&owned)[kCount], const calls::Handle& inShop) {
    const calls::Handle in = calls::vehicleOf(ped);
    const uint32_t sitsIn = in ? hooks::lookOf(in.a, in.b) : 0;
    static uint32_t before = 0;  // only getting in counts: another one can be ordered from the seat
    if (sitsIn && sitsIn != before) setOut(sitsIn);
    before = sitsIn;
    if (!g_out) return;
    const calls::Vec p = calls::position(ped);
    hooks::Twin v;
    uint32_t look = 0;
    for (int i = 0; hooks::made(i, v, look); i++) {
        const calls::Handle h{v.a, v.b};
        if (!h || !look || look == g_out || h == in || h == inShop || !calls::exists(h)) continue;  // the shop's: a test boat registered there is not the one out, and went as soon as the camera looked past it (2026-12-25)
        const calls::Vec b = calls::position(h);
        const float d = std::hypot(b.x - p.x, b.y - p.y);
        if (d < 8) continue;  // the player may stand on it
        bool atHome = false;
        for (int g = 0; g < kCount; g++)
            for (int k = 0; owned[g] && k < kAll[g].count; k++) atHome |= std::hypot(kAll[g].berths[k].x - b.x, kAll[g].berths[k].y - b.y) < 6;
        if (atHome) continue;
        if (d < 150 && (host::native(0x272487E09EC3EA2Aull, {h.a, h.b}) & 0xFF)) {  // IS_ENTITY_ON_SCREEN: not before the player's eyes
            sky::look(ped, h);
            continue;
        }
        takeAway(h);
        return game::logf("the boat that was out before goes back to its berth (%08X)", look);
    }
}

// The boat that is out has the game's own icon for the vehicle in use, on the map and over the boat itself (seen 2026-12-21), without being that
// vehicle. BLIP_ADD_FOR_ENTITY gives 0 for the boats and _BLIP_SET_ATTACHED_ENTITY does not tie it, so it is moved to the boat every frame. The id is kept where the next copy of the mod finds it after a hot reload.
// No letter of a character on it (the user, 2026-12-26): a boat is not one character's. Two modifiers for the moments after a delivery, as a car's icon has
// (read 2026-12-21), which the game takes off again.
constexpr uint32_t kDelivered[2] = {0x4187AB6F, 0x28A7FF11};
static int32_t g_icon = -1;
static float g_above = 0;  // metres from the boat's origin to above its highest point
static bool g_pulse = false;  // when the icon is made next
void pulseIcon() {
    g_pulse = true;  // the icon of the boat is made in the next frame, as it is the one out now
}
void keepIcon() {
    constexpr uint32_t kStyle = 0xD5287ECC, kBoat = 0x525CC367;  // blip_style_personal_vehicle, blip_boat
    constexpr const char* kKept = "ViceGarageBoats-icon";
    int32_t& icon = g_icon;
    static calls::Handle on;
    if (icon < 0) {  // first: one left by the copy before
        char t[16] = "";
        icon = GetEnvironmentVariableA(kKept, t, sizeof(t)) ? atoi(t) : 0;
    }
    hooks::Twin w;
    if (g_out) w = hooks::withLook(g_out, [](uint64_t a, uint64_t b) { return calls::exists({a, b}); });
    const calls::Handle boat{w.a, w.b};
    if (boat && boat == on && blips::there(icon)) {  // the game does not move it with the boat (no way to tie it to one found): it follows
        const calls::Vec p = calls::position(boat);
        host::native(0x1DC2B631B0098B0Aull, {static_cast<uint32_t>(icon), calls::two(p.x, p.y), calls::two(p.z + g_above, 0)});  // SET_BLIP_COORDS
        return;
    }
    if (icon) game::logf("the boat's icon %d is taken off the map: %s", icon, !boat ? "the boat is not there" : boat == on ? "the game has no such icon any more" : "it is another boat, or made anew");
    blips::remove(icon);
    icon = 0, on = {};
    SetEnvironmentVariableA(kKept, nullptr);
    if (!boat || !owned::read(host::gameBase(), g_all)) return;
    const owned::Vehicle* v = g_all.byLook(g_out);
    const calls::Vec p = calls::position(boat);
    alignas(16) float low[4] = {}, high[4] = {};  // GET_MODEL_DIMENSIONS: the boat is there, so its model is loaded
    host::native(0x2FAB58182347222Aull, {host::native(0x6DEF2C9A2589560Cull, {boat.a, boat.b}), reinterpret_cast<uint64_t>(low), reinterpret_cast<uint64_t>(high)});
    g_above = (high[2] > 0 && high[2] < 30 ? high[2] : 3) + 1;
    const int32_t made = static_cast<int32_t>(host::native(0x09692FFDAAB262ACull, {kStyle, calls::two(p.x, p.y), calls::two(p.z, 0)}));  // BLIP_ADD_FOR_COORDS
    if (made <= 0) return;
    const uint32_t id = static_cast<uint32_t>(made);
    host::native(0xF812ADA38B08B2CDull, {id, kBoat, 0});        // SET_BLIP_SPRITE
    if (v) host::native(0xDDBB343E2839E45Eull, {id, v->key});   // _BLIP_SET_TEXT_BY_HASH: the boat's name
    if (g_pulse)
        for (const uint32_t m : kDelivered) host::native(0x40E921D099D2C9B5ull, {id, m});
    g_pulse = false;
    icon = made, on = boat;
    game::logf("the boat's icon %d is put on the map at %.0f, %.0f", made, p.x, p.y);
    char t[16];
    snprintf(t, sizeof(t), "%d", made);
    SetEnvironmentVariableA(kKept, t);
}

// The boat that is out has its berth all the while, so the game puts it there once more when the player comes back: only one may be there.
void oneOfEach(const calls::Handle& ped) {
    const auto there = [](uint64_t a, uint64_t b) { return calls::exists({a, b}); };
    const calls::Handle in = calls::vehicleOf(ped);
    hooks::Twin w = hooks::twin(in.a, in.b, there);
    if (!w.a) return;
    if (!in) {  // on foot: the one they stand on stays
        const calls::Vec p = calls::position(ped), b = calls::position({w.a, w.b});
        const hooks::Twin other = hooks::twin(w.a, w.b, there);
        const calls::Vec o = calls::position({other.a, other.b});
        if (other.a && std::hypot(b.x - p.x, b.y - p.y) < std::hypot(o.x - p.x, o.y - p.y)) w = other;
    }
    takeAway({w.a, w.b});
    game::logf("the same boat was there twice: one is taken away");
}

// When the player switches character, the game puts the vehicle the other one used last beside them once more. The boat that is out is still there, as this mod
// keeps it, so it lay there twice, and the new one was no boat of the player's to this mod (seen 2026-12-26, B-067). Both have the number of the stored vehicle on them.
void knowAgain(const calls::Handle& ped) {
    static ULONGLONG next = 0;
    const ULONGLONG t = GetTickCount64();
    if (!g_out || t < next) return;
    next = t + 1000;
    const hooks::Twin w = hooks::withLook(g_out, [](uint64_t a, uint64_t b) { return calls::exists({a, b}); });
    const calls::Handle boat{w.a, w.b};
    const auto number = [](const calls::Handle& h) { return host::native(0xCB9B2320262E3240ull, {h.a, h.b, kStoredAs}) & 0xFF ? host::native(0x889D0264BB249D8Dull, {h.a, h.b, kStoredAs}) & 0xFFFFFFFF : 0; };  // DECOR_EXIST_ON, DECOR_GET_INT
    if (!boat) return;
    const uint64_t is = number(boat);
    const calls::Vec p = calls::position(ped), b = calls::position(boat);
    if (!is || std::hypot(b.x - p.x, b.y - p.y) > 150) return;
    calls::Handle again{};
    calls::vehiclesNear(b.x, b.y, 60, [&](const calls::Handle& h) { if (!(h == boat) && !isMine(h) && number(h) == is && isBoat(h)) again = h; });
    if (!again) return;
    game::logf("the game has made boat %08X once more", g_out);
    hooks::own(again.a, again.b, g_out);  // oneOfEach takes one of them away
}

// A boat that is not in use belongs in a marina. When the game finds no place for the vehicle in use it gives it the ordered one's, and that
// can be a car's garage, or none at all. Such a boat gets a berth; while there is none it stays as it is.
void berthLeftOver(uint8_t* base, uint32_t inventory, const bool (&owned)[kCount]) {
    static uint32_t lo = 0, hi = 0;
    static ULONGLONG since = 0, again = 0;
    const ULONGLONG t = GetTickCount64();
    if (t < again || !owned::read(base, g_all)) return;
    const owned::Vehicle* left = nullptr;  // one there is a berth for, before any there is none for
    bool can = false;
    for (int i = 0; i < g_all.count && !can; i++)
        if (const owned::Vehicle& v = g_all.all[i]; v.boat && !v.inUse() && v.look && !inBerth(v))
            if (can = berths(base, 0, 0, owned, sizeOf(v.key)).marina >= 0; can || !left) left = &v;
    if (!left) return void(lo = hi = 0);
    if (left->idLo != lo || left->idHi != hi) return void((lo = left->idLo, hi = left->idHi, since = t));
    if (t - since < 3000) return;  // the game may be in the middle of changing places
    const bool done = toBerth(base, *left, inventory, owned);
    game::logf("a boat was not in a berth of a marina that fits it: %s", done ? "it has a berth now" : "no berth is free");
    lo = hi = 0, again = t + (done ? 0 : 60000);
}

int freeIn(uint8_t* base, int marina) {
    static owned::Holder h;
    if (!owned::holderOf(base, kAll[marina].item, h)) return -1;
    int n = 0;
    for (int i = 0; i < kAll[marina].count + marinas::kSpare; i++) {
        const uint32_t slot = marinas::berthName(i < kAll[marina].count ? marinas::slotOf(kAll[marina], i) : marinas::kBerths + i - kAll[marina].count);
        bool taken = false;
        for (int t = 0; t < h.count; t++) taken |= h.taken[t] == slot;
        n += !taken;
    }
    return n;
}

Room room(uint8_t* base, const bool (&owned)[kCount], Size size) {
    const Berths b = berths(base, 0, 0, owned, size);
    return {b.free, b.all};
}

// The game has boats of its own lie at the piers, also where the player's berths are, and puts new ones there when they are gone. They are taken away,
// but not before the player's eyes, nor one with somebody in it, one a script needs, or one the player came with.
void keepFree(const calls::Handle& ped, const bool (&owned)[kCount]) {
    static ULONGLONG next = 0;
    static calls::Handle came[8];
    static int newest = 0;
    if (const calls::Handle in = calls::vehicleOf(ped); in && !(in == came[newest])) came[newest = (newest + 1) % 8] = in;
    const ULONGLONG t = GetTickCount64();
    if (t < next) return;
    next = t + 2000;
    const calls::Vec p = calls::position(ped);
    for (int g = 0; g < kCount; g++) {
        const marinas::Marina& m = kAll[g];
        if (!owned[g] || std::hypot(m.berths[0].x - p.x, m.berths[0].y - p.y) > 250) continue;
        float x = 0, y = 0, reach = 0;
        for (int i = 0; i < m.count; i++) x += m.berths[i].x / m.count, y += m.berths[i].y / m.count;
        for (int i = 0; i < m.count; i++) reach = std::fmax(reach, std::hypot(m.berths[i].x - x, m.berths[i].y - y));
        calls::Handle away[16];
        int n = 0;
        calls::vehiclesNear(x, y, reach + 20, [&](const calls::Handle& h) {
            const calls::Vec b = calls::position(h);
            bool there = false, his = isMine(h);
            for (int i = 0; i < m.count; i++) there |= sizes::covers(m.berths[i].size, m.berths[i].heading * kDegree, b.x - m.berths[i].x, b.y - m.berths[i].y);
            for (const calls::Handle& c : came) his |= c == h;
            if (n == 16 || !there || his || !isBoat(h)) return;
            if (host::native(0xB24B442EEC7E6F09ull, {h.a, h.b}) & 0xFF) return;  // IS_ENTITY_A_MISSION_ENTITY
            if (!(host::native(0x355B131B1FAD3E4Eull, {h.a, h.b, calls::s32(0xFFFFFFFF), 0}) & 0xFF)) return;  // IS_VEHICLE_SEAT_FREE: the driver's
            if (std::hypot(b.x - p.x, b.y - p.y) < 100 && (host::native(0x272487E09EC3EA2Aull, {h.a, h.b}) & 0xFF)) return;  // IS_ENTITY_ON_SCREEN
            away[n++] = h;
        });
        for (int i = 0; i < n; i++) takeAway(away[i]);
        if (n) game::logf("%d of the game's boats lay in the berths of %s: taken away", n, m.name);
    }
}

bool bringBack(uint8_t* base, uint32_t inventory, const boats::Kind& kind, uint32_t number, uint32_t look, int marina, int berth) {
    const uint32_t slot = marinas::berthName(berth);
    static owned::Holder h;
    uint32_t price = 0;
    owned::Money money;
    if (!owned::read(base, g_all)) return false;
    for (int i = 0; i < g_all.count; i++)
        if (g_all.all[i].number == number) return game::logf("boat %08X is there already", number), false;
    if (!owned::holderOf(base, kAll[marina].item, h) || !owned::money(base, money) || !listing::price(kind.item, price)) return game::logf("%08X can't be brought back now", kind.item), false;
    for (int t = 0; t < h.count; t++)
        if (h.taken[t] == slot) return game::logf("berth %d of %s is taken", berth, kAll[marina].name), false;
    if (!pay(inventory, money, kind.item, price, 0, h, slot)) return false;
    const owned::Vehicle* v = arrived(base, kind.item, slot);
    if (!v) return game::logf("%08X was given but is not there yet", kind.item), later({kind.item, number, look, slot, kAll[marina].item});
    fillIn(*v, number, look, slot, kAll[marina].item);
    return true;
}

bool enroll(uint8_t* base, const calls::Handle& boat, uint32_t inventory, const bool (&owned)[kCount]) {
    const boats::Kind* kind = kindOf(boat);
    uint32_t price = 0;
    if (!kind || !kind->keeps || isMine(boat)) return false;
    if (!listing::price(kind->item, price)) return game::logf("the game has no price for %08X", kind->item), false;
    const uint32_t fee = sale::boatFee(price, static_cast<int>(kind->size()), settings::now().registering);
    bool done = into(base, boat, *kind, inventory, price, fee, owned);
    if (!done)
        if (const boats::Kind* other = sameModel(*kind); other && (done = into(base, boat, *other, inventory, price, fee, owned))) game::logf("registered as %08X instead", other->item);
    return done;
}

}  // namespace dock
