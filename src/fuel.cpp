#include "fuel.h"

#include <windows.h>

#include <cstdio>

#include "dock.h"
#include "fuel_rules.h"
#include "game.h"
#include "gifts.h"
#include "owned.h"
#include "settings.h"
#include "words.h"

namespace fuel {
namespace {

struct Tank { float room = 0, level = 0; };
Tank tankOf(const calls::Handle& v) {  // _GET_VEHICLE_PETROL_CAPACITY_AND_LEVEL
    alignas(16) float room[4] = {}, level[4] = {};
    host::native(0x9D3825FF88C2ACF0ull, {v.a, v.b, reinterpret_cast<uint64_t>(room), reinterpret_cast<uint64_t>(level)});
    return {room[0], level[0]};
}
void fill(const calls::Handle& v, float share) { host::native(0x27AF2B2CB362AC7Bull, {v.a, v.b, calls::bits(share < 1 ? share : 1)}); }  // _SET_PETROL_LEVEL_FRACTION

Filling g_filling;
calls::Handle g_boat;  // being filled up
int g_said = -1;       // the pump where the player has been told something; until the boat leaves it
bool g_low = false;

void finish(uint8_t* base, uint32_t inventory, const Tank& t, uint64_t now) {
    const calls::Handle boat = g_boat;
    g_boat = {};
    uint32_t dollars = g_filling.owed(now);
    if (!dollars) return;
    char s[300];
    owned::Money m;
    const bool found = owned::money(base, m), spent = found && m.dollars < dollars;  // on something else in the meantime
    if (spent) dollars = static_cast<uint32_t>(m.dollars), fill(boat, g_filling.bought(dollars) / t.room);
    if (found && (!dollars || gifts::spend(inventory, m, dollars))) {
        const bool all = spent || g_filling.done(now);
        words::fill(s, all && !spent && !g_filling.short_of() ? TR("The tank is full. The fuel was ${dollars}.") : all ? TR("You have no money for more fuel. It was ${dollars}.") : TR("The fuel was ${dollars}."), {{"dollars", words::Number(dollars)}});
    } else {
        fill(boat, g_filling.from() / t.room);  // not paid for
        words::fill(s, TR("The fuel could not be paid for."));
    }
    host::subtitle(s);
    game::logf("at a pump: %s", s);
}

}  // namespace

void saveLoaded() { g_boat = {}, g_said = -1, g_low = false; }

void look(uint8_t* base, const calls::Handle& ped, const calls::Vec& p, bool inShop) {
    if (inShop) {  // the boat lies still beside the shop's pump while its menu is open: nobody asked for fuel (2026-12-25)
        if (g_boat && calls::exists(g_boat)) finish(base, calls::inventoryOf(ped), tankOf(g_boat), GetTickCount64());
        g_boat = {};
        return;
    }
    const calls::Handle v = calls::vehicleOf(ped);
    if (!v || !dock::isBoat(v)) {
        if (g_boat && calls::exists(g_boat)) finish(base, calls::inventoryOf(ped), tankOf(g_boat), GetTickCount64());
        return saveLoaded();
    }
    const Tank t = tankOf(v);
    if (!(t.room > 0)) return;
    if (!settings::now().fuel) {  // boats need none: the tank never gets empty
        g_boat = {};
        if (t.level < t.room / 2) fill(v, 1);
        return;
    }
    const uint64_t now = GetTickCount64();
    const int pump = nearest(p.x, p.y, kReach);
    const bool still = calls::speed(v) <= kSpeed;
    if (g_boat) {
        if (g_boat == v && pump >= 0 && still && !g_filling.done(now)) return fill(v, g_filling.level(now) / t.room);
        if (g_boat == v) fill(v, g_filling.level(now) / t.room);
        return finish(base, calls::inventoryOf(ped), t, now);
    }
    if (nearest(p.x, p.y, kReach + 6) < 0) g_said = -1;
    if (pump >= 0 && still && g_said < 0) {
        g_said = pump;
        if (t.level >= t.room * kFull) return;
        owned::Money m;
        if (!owned::money(base, m)) return game::logf("the player's money was not found");
        if (g_filling.start(now, t.room, t.level, m.dollars)) g_boat = v, host::subtitle(EN("Filling up. Stay at the pump."));
        else host::subtitle(EN("You have no money for fuel."));
        return;
    }
    const bool low = t.level < t.room * kLow;
    if (low && !g_low) host::subtitle(EN("This boat is low on fuel. Stop beside a pump on any dock to fill up."));
    g_low = low;
}

}  // namespace fuel
