#include "dock.h"

#include <windows.h>

#include <cmath>

#include "boat_rules.h"
#include "boats.h"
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
// The free berths in the player's marinas, and one of them, in the marina nearest to the dock.
Berths berths(uint8_t* base, int dock, const bool (&owned)[kCount]) {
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
        const float d = std::hypot(kAll[g].at.x - kAll[dock].at.x, kAll[g].at.y - kAll[dock].at.y);
        if (first && d < least) least = d, b.marina = g, b.slot = first, b.holder = h;
    }
    return b;
}

// What the game writes itself into the item of a vehicle it registers, and changes when the vehicle comes into use or is put away.
void write(uint8_t* item, int at, uint32_t v) { rows::copy(item + at, &v, 4); }
// +44: it is the one its character uses. Without that the delivery app has "Empty" under the player's own vehicles.
void setInUse(uint8_t* item, uint32_t who) { write(item, 0x44, 1), write(item, 0x54, 0), write(item, 0x58, who), write(item, 0x6C, 0x800), write(item, 0x70, 0); }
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

// The vehicle the character used so far makes way: a boat into a berth, a car to those that have no garage. It stays where it is in the world.
bool putAway(uint8_t* base, int at, const owned::Vehicle was, uint32_t inventory, const bool (&owned)[kCount]) {
    owned::Holder to;
    uint32_t slot = 0, garage = 0;
    if (was.boat) {
        const Berths b = berths(base, at, owned);
        if (b.marina >= 0) to = b.holder, slot = b.slot, garage = kAll[b.marina].item;
    } else if (owned::holderOf(base, owned::In::loose, to)) slot = owned::freeSlot(owned::In::loose, to);
    if (!slot || !gifts::move(inventory, was.idLo, was.idHi, to.idLo, to.idHi, slot)) return false;
    if (const owned::Vehicle* w = find(base, was.idLo, was.idHi)) setAway(w->item, was.boat ? slot : 0, garage);
    return true;
}

bool enroll(uint8_t* base, int at, const calls::Handle& boat, const boats::Kind& kind, uint32_t inventory, const owned::Money& money, uint32_t price, uint32_t fee,
            const bool (&owned)[kCount]) {
    const uint32_t who = owned::whoOf(inventory);
    owned::Holder use;
    const uint32_t slot = owned::holderOf(base, owned::In::use, use) ? owned::freeSlot(owned::In::use, use) : 0;
    if (!who || !slot) return game::logf("no place for the boat among the vehicles in use"), false;
    const uint32_t look = static_cast<uint32_t>(host::native(0xB06B500DCD937238ull, {boat.a, boat.b, 0}));  // the game keeps how it looks
    if (!look) return game::logf("the game did not keep the boat's look"), false;
    if (!pay(inventory, money, kind.item, price, fee, use, slot)) return false;
    // Paid for: from here on it is the player's whatever happens.
    uint32_t lo = 0, hi = 0;
    for (const ULONGLONG end = GetTickCount64() + 2000; !lo && GetTickCount64() < end; host::wait(0))
        if (owned::read(base, g_all))
            for (int i = 0; i < g_all.count; i++)
                if (const owned::Vehicle& v = g_all.all[i]; v.key == kind.item && v.slot == slot && !v.look) lo = v.idLo, hi = v.idHi;
    const owned::Vehicle* v = find(base, lo, hi);
    if (!v) return game::logf("the boat was bought but is not there"), true;
    const uint32_t number = static_cast<uint32_t>(GetTickCount64()) * 0x9E3779B1u | 1;
    const uint8_t one = 1;
    write(v->item, 0x5C, number), write(v->item, 0x68, look), rows::copy(v->item + 0x80, &one, 1);

    if (const owned::Vehicle* was = g_all.inUse(who); was && !putAway(base, at, *was, inventory, owned)) {
        game::logf("the vehicle in use could not be put away, so the new boat goes to its berth");
        const Berths b = berths(base, at, owned);
        if (b.marina >= 0 && gifts::move(inventory, lo, hi, b.holder.idLo, b.holder.idHi, b.slot))
            if (const owned::Vehicle* n = find(base, lo, hi)) setAway(n->item, b.slot, kAll[b.marina].item);
        return true;
    }
    if (const owned::Vehicle* n = find(base, lo, hi)) setInUse(n->item, who);
    alignas(16) static uint32_t item[64];
    memset(item, 0, sizeof(item));
    item[0] = 0x80000000, item[2] = lo, item[3] = hi, item[4] = inventory, item[5] = 2;
    host::native(0x9B10D2F10DC7C11Eull, {calls::s32(inventory), boat.a, boat.b, reinterpret_cast<uint64_t>(item)});  // this very boat is that item
    host::native(0x562E51A9867EED7Dull, {boat.a, boat.b});  // SET_VEHICLE_FIXED, as a pay and spray does
    return true;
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

// Another item of the game for the same model that can be registered: the game has two of some boats (Skivvy, Airgator, Lure Predator) and
// refuses to sell the first of them (status 6, seen 2026-12-21), so registering falls back to the other.
const boats::Kind* sameModel(const boats::Kind& k) {
    const uint64_t model = host::native(0x745232A5EAF4CDBFull, {k.model});
    for (const boats::Kind& o : boats::kKinds)
        if (&o != &k && o.keeps && o.item != k.item && host::native(0x745232A5EAF4CDBFull, {o.model}) == model) return &o;
    return nullptr;
}

int g_said = -1;  // the dock where the player has been told; until he leaves it
calls::Handle g_mine;  // registered here

}  // namespace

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
    const bool done = putAway(base, 0, *left, inventory, owned);
    game::logf("a boat was not in a marina: %s", done ? "it has a berth now" : "no berth is free");
    lo = hi = 0, again = t + (done ? 0 : 60000);
}

int freeBerths(uint8_t* base, const bool (&owned)[kCount]) { return berths(base, 0, owned).free; }

bool isBoat(const calls::Handle& v) { return kindOf(v) != nullptr; }

void saveLoaded() { g_said = -1, g_mine = {}; }

void look(uint8_t* base, const calls::Handle& ped, const calls::Vec& p, const bool (&owned)[kCount]) {
    int at = 0;
    boats::AtDock d;
    for (int g = 0; g < kCount; g++)
        if (const float m = std::hypot(kAll[g].dock.x - p.x, kAll[g].dock.y - p.y); m < d.metres) d.metres = m, at = g;
    if (d.metres > boats::kDockRadius + 6) g_said = -1;
    if (d.metres > boats::kDockRadius || g_said == at) return;
    const calls::Handle v = calls::vehicleOf(ped);
    if (!v) return;
    d.speed = calls::speed(v);
    if (!(d.speed <= boats::kDockSpeed)) return;

    const boats::Kind* kind = kindOf(v);
    const uint32_t inventory = calls::inventoryOf(ped);
    if (!owned::read(base, g_all)) return;
    const owned::Vehicle* inUse = g_all.inUse(owned::whoOf(inventory));
    d.boat = kind != nullptr, d.keeps = kind && kind->keeps;
    d.mine = v == g_mine || hooks::isOwn(v.a, v.b);
    d.inUse = inUse != nullptr, d.boatInUse = inUse && inUse->boat;
    if (owned::Holder loose; owned::holderOf(base, owned::In::loose, loose)) d.loose = loose.count;
    for (const bool o : owned) d.marinas += o;
    d.berths = berths(base, at, owned).free;
    const boats::Dock what = boats::atDock(d);
    if (what == boats::Dock::wait) return;
    g_said = at;
    char t[200];
    uint32_t price = 0;
    if (what == boats::Dock::yes && !listing::price(kind->item, price)) return game::logf("the game has no price for %08X", kind->item);
    const uint32_t fee = sale::registerFee(price, settings::now().registering);
    switch (what) {
        case boats::Dock::yes:
            if (owned::Money m; !owned::money(base, m)) snprintf(t, sizeof(t), "The boat could not be registered."), game::logf("the player's money was not found");
            else if (m.dollars < fee) snprintf(t, sizeof(t), "Registering this boat costs $%u. You don't have enough money.", fee);
            else if (enroll(base, at, v, *kind, inventory, m, price, fee, owned)) g_mine = v, snprintf(t, sizeof(t), "Your boat is registered and repaired. The fee was $%u.", fee);
            else if (const boats::Kind* other = sameModel(*kind); other && enroll(base, at, v, *other, inventory, m, price, fee, owned))
                g_mine = v, snprintf(t, sizeof(t), "Your boat is registered and repaired. The fee was $%u.", fee), game::logf("registered as %08X instead", other->item);
            else snprintf(t, sizeof(t), "The boat could not be registered.");
            break;
        case boats::Dock::notBoat: snprintf(t, sizeof(t), "Only boats can be registered here."); break;
        case boats::Dock::kind: snprintf(t, sizeof(t), "This kind of boat can't be registered."); break;
        case boats::Dock::mine: return;
        case boats::Dock::marina: snprintf(t, sizeof(t), "You need a marina to register a boat. The realty app on your phone sells them."); break;
        case boats::Dock::berth: snprintf(t, sizeof(t), "There is no free berth in your marinas."); break;
        default: snprintf(t, sizeof(t), "You have too many cars without a garage. Make room for the one you use first."); break;
    }
    host::subtitle(t);
    game::logf("at the dock of %s: %s", kAll[at].name, t);
}

}  // namespace dock
