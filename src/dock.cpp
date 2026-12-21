#include "dock.h"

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

namespace dock {
namespace {

using marinas::kAll;
using marinas::kCount;

struct Berths { int free = 0, marina = -1; uint32_t slot = 0; owned::Holder holder; };
// The free berths in the player's marinas, and one of them, in the marina nearest to that place.
Berths berths(uint8_t* base, float x, float y, const bool (&owned)[kCount]) {
    static owned::Holder h;
    Berths b;
    float least = 1e9f;
    for (int g = 0; g < kCount; g++) {
        if (!owned[g] || !owned::holderOf(base, kAll[g].item, h)) continue;
        uint32_t first = 0;
        for (int i = 0; i < kAll[g].count; i++) {
            bool taken = false;
            for (int t = 0; t < h.count; t++) taken |= h.taken[t] == marinas::berthName(i);
            if (taken) continue;
            b.free++;
            if (!first) first = marinas::berthName(i);
        }
        const float d = std::hypot(kAll[g].at.x - x, kAll[g].at.y - y);
        if (first && d < least) least = d, b.marina = g, b.slot = first, b.holder = h;
    }
    return b;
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
    const bool bought = gifts::buy(inventory, money, item, into.idLo, into.idHi, slot);
    listing::setPriceOf(item, price);
    return bought;
}

// A boat that is not in a marina gets a berth.
bool toBerth(uint8_t* base, const owned::Vehicle was, uint32_t inventory, const bool (&owned)[kCount]) {
    const Berths b = berths(base, 0, 0, owned);
    if (b.marina < 0 || !gifts::move(inventory, was.idLo, was.idHi, b.holder.idLo, b.holder.idHi, b.slot)) return false;
    if (const owned::Vehicle* w = find(base, was.idLo, was.idHi)) setAway(w->item, b.slot, kAll[b.marina].item);
    return true;
}

// Registers the boat straight into a berth. It never becomes the vehicle the character uses: that stays the car it was.
bool into(uint8_t* base, const calls::Handle& boat, const boats::Kind& kind, uint32_t inventory, uint32_t price, uint32_t fee, const bool (&owned)[kCount]) {
    const calls::Vec p = calls::position(boat);
    const Berths b = berths(base, p.x, p.y, owned);
    owned::Money money;
    if (b.marina < 0) return game::logf("no berth is free"), false;
    if (!owned::money(base, money) || money.dollars < fee) return game::logf("not enough money for the fee of $%u", fee), false;
    const uint32_t look = static_cast<uint32_t>(host::native(0xB06B500DCD937238ull, {boat.a, boat.b, 0}));  // the game keeps how it looks
    if (!look) return game::logf("the game did not keep the boat's look"), false;
    if (!pay(inventory, money, kind.item, price, fee, b.holder, b.slot)) return false;
    // Paid for: from here on it is the player's whatever happens.
    uint32_t lo = 0, hi = 0;
    for (const ULONGLONG end = GetTickCount64() + 2000; !lo && GetTickCount64() < end; host::wait(0))
        if (owned::read(base, g_all))
            for (int i = 0; i < g_all.count; i++)
                if (const owned::Vehicle& v = g_all.all[i]; v.key == kind.item && v.slot == b.slot && !v.look) lo = v.idLo, hi = v.idHi;
    const owned::Vehicle* v = find(base, lo, hi);
    if (!v) return game::logf("the boat was bought but is not there"), true;
    const uint32_t number = static_cast<uint32_t>(GetTickCount64()) * 0x9E3779B1u | 1;
    const uint8_t one = 1;
    write(v->item, 0x5C, number), write(v->item, 0x68, look), rows::copy(v->item + 0x80, &one, 1);
    setAway(v->item, b.slot, kAll[b.marina].item);
    hooks::own(boat.a, boat.b, look);
    host::native(0x562E51A9867EED7Dull, {boat.a, boat.b});  // SET_VEHICLE_FIXED, as a pay and spray does
    game::logf("%08X is registered for $%u and has a berth at %s", kind.item, fee, kAll[b.marina].name);
    return true;
}

// Another item of the game for the same model that can be registered: the game has two of some boats (Skivvy, Airgator, Lure Predator) and
// refuses to sell the first of them (status 6, seen 2026-12-21), so registering falls back to the other.
const boats::Kind* sameModel(const boats::Kind& k) {
    const uint64_t model = host::native(0x745232A5EAF4CDBFull, {k.model});
    for (const boats::Kind& o : boats::kKinds)
        if (&o != &k && o.keeps && o.item != k.item && host::native(0x745232A5EAF4CDBFull, {o.model}) == model) return &o;
    return nullptr;
}

// The car each character used last, to be given back when the game puts a boat in its place.
struct Car { uint32_t lo = 0, hi = 0, state = 0; };
Car g_car[2];

}  // namespace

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
static uint32_t g_out = 0;  // the look of the boat that is out
void saveLoaded() { g_out = 0, g_car[0] = g_car[1] = {}; }

// A boat is never the vehicle in use (the user's rule). The game makes a stored vehicle that is one when it is driven off its garage's ground,
// and sends the one before it to a garage. So the boat's record goes back to a berth, and the car is in use again.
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
    const calls::Vec p = calls::position(boat);  // far off and deep down, where the game clears it away by itself
    host::native(0x53E25C7ADC65CCAEull, {boat.a, boat.b, calls::two(p.x + 3000, p.y - 3000), calls::bits(-150), 0, 0, 0, 0});  // SET_ENTITY_COORDS_NO_OFFSET
    alignas(16) uint64_t left[2] = {boat.a, boat.b};
    host::native(0xBE729DC69D64058Bull, {reinterpret_cast<uint64_t>(left)});  // SET_VEHICLE_AS_NO_LONGER_NEEDED
}

// As with the cars of the delivery app: the boat that was ordered, registered or got into last is out, any other is back in its berth. The
// berth is still its own, so it only has to go, and the game puts it there when the player comes to the marina.
void out(uint32_t look) { g_out = look; }
void sendBack(const calls::Handle& ped, const bool (&owned)[kCount]) {
    const calls::Handle in = calls::vehicleOf(ped);
    const uint32_t sitsIn = in ? hooks::lookOf(in.a, in.b) : 0;
    static uint32_t before = 0;  // only getting in counts: another one can be ordered from the seat
    if (sitsIn && sitsIn != before) g_out = sitsIn;
    before = sitsIn;
    if (!g_out) return;
    const calls::Vec p = calls::position(ped);
    hooks::Twin v;
    uint32_t look = 0;
    for (int i = 0; hooks::made(i, v, look); i++) {
        const calls::Handle h{v.a, v.b};
        if (!h || !look || look == g_out || h == in || !calls::exists(h)) continue;
        const calls::Vec b = calls::position(h);
        const float d = std::hypot(b.x - p.x, b.y - p.y);
        if (d < 8) continue;  // the player may stand on it
        bool atHome = false;
        for (int g = 0; g < kCount; g++)
            for (int k = 0; owned[g] && k < kAll[g].count; k++) atHome |= std::hypot(kAll[g].berths[k].x - b.x, kAll[g].berths[k].y - b.y) < 6;
        if (atHome) continue;
        if (d < 150 && (host::native(0x272487E09EC3EA2Aull, {h.a, h.b}) & 0xFF)) continue;  // IS_ENTITY_ON_SCREEN: not before the player's eyes
        takeAway(h);
        return game::logf("the boat that was out before goes back to its berth (%08X)", look);
    }
}

// The boat that is out has its berth all the while, so the game puts it there once more when the player comes back: only one may be there.
void oneOfEach(const calls::Handle& in) {
    const hooks::Twin w = hooks::twin(in.a, in.b, [](uint64_t a, uint64_t b) { return calls::exists({a, b}); });
    if (!w.a) return;
    takeAway({w.a, w.b});
    game::logf("the same boat was there twice: one is taken away");
}

// A boat that is not in use belongs in a marina. When the game finds no place for the vehicle in use it gives it the ordered one's, and that
// can be a car's garage, or none at all. Such a boat gets a berth; while there is none it stays as it is.
void berthLeftOver(uint8_t* base, uint32_t inventory, const bool (&owned)[kCount]) {
    static uint32_t lo = 0, hi = 0;
    static ULONGLONG since = 0, again = 0;
    const ULONGLONG t = GetTickCount64();
    if (t < again || !owned::read(base, g_all)) return;
    const owned::Vehicle* left = nullptr;
    for (int i = 0; i < g_all.count && !left; i++)
        if (const owned::Vehicle& v = g_all.all[i]; v.boat && !v.inUse() && v.look && marinas::byItem(v.garage) < 0) left = &v;
    if (!left) return void(lo = hi = 0);
    if (left->idLo != lo || left->idHi != hi) return void((lo = left->idLo, hi = left->idHi, since = t));
    if (t - since < 3000) return;  // the game may be in the middle of changing places
    const bool done = toBerth(base, *left, inventory, owned);
    game::logf("a boat was not in a marina: %s", done ? "it has a berth now" : "no berth is free");
    lo = hi = 0, again = t + (done ? 0 : 60000);
}

int freeBerths(uint8_t* base, const bool (&owned)[kCount]) { return berths(base, 0, 0, owned).free; }

bool enroll(uint8_t* base, const calls::Handle& boat, uint32_t inventory, const bool (&owned)[kCount]) {
    const boats::Kind* kind = kindOf(boat);
    uint32_t price = 0;
    if (!kind || !kind->keeps || isMine(boat)) return false;
    if (!listing::price(kind->item, price)) return game::logf("the game has no price for %08X", kind->item), false;
    const uint32_t fee = sale::registerFee(price, settings::now().registering);
    bool done = into(base, boat, *kind, inventory, price, fee, owned);
    if (!done)
        if (const boats::Kind* other = sameModel(*kind); other && (done = into(base, boat, *other, inventory, price, fee, owned))) game::logf("registered as %08X instead", other->item);
    return done;
}

}  // namespace dock
