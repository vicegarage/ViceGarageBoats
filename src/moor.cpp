#include "moor.h"

#include <windows.h>

#include <cmath>

#include "bring.h"
#include "dock.h"
#include "game.h"
#include "hooks.h"
#include "host.h"
#include "made.h"
#include "owned.h"

namespace moor {
namespace {

using marinas::kAll;
using marinas::kCount;

constexpr float kNear = 250;  // m from a marina's middle: its boats are put out
constexpr float kFar = 400;   // and taken away again, when none of them is the player's

struct Lying { uint32_t look = 0; calls::Handle boat; int marina = -1; };
Lying g_lying[marinas::kBerths * kCount];
uint32_t g_making = 0;  // the look of the boat being made now, 0: none
int g_makingAt = -1, g_makingBerth = -1;
uint32_t g_failed = 0;
ULONGLONG g_failedUntil = 0, g_next = 0;
owned::List g_all;

int nearest(const calls::Vec& p, float within, const bool (&owned)[kCount]) {
    int best = -1;
    float d = within;
    for (int i = 0; i < kCount; i++)
        if (const float m = std::hypot(kAll[i].at.x - p.x, kAll[i].at.y - p.y); owned[i] && m < d) d = m, best = i;
    return best;
}
int berthOf(const marinas::Marina& m, uint32_t slot) {
    for (int i = 0; i < m.count; i++)
        if (marinas::berthName(marinas::slotOf(m, i)) == slot) return i;
    return -1;
}
Lying* lyingFor(uint32_t look) {
    for (Lying& l : g_lying)
        if (l.look == look) return &l;
    return nullptr;
}
Lying* freeRow() {
    for (Lying& l : g_lying)
        if (!l.look) return &l;
    return nullptr;
}

}  // namespace

void frame(uint8_t* base, const calls::Handle& ped, const bool (&owned)[kCount]) {
    if (g_making) {
        calls::Handle v;
        const int r = made::poll(v);
        if (r == 0) return;
        if (r > 0 && calls::exists(v)) {
            host::native(0xFA46D9A65154FBB0ull, {v.a, v.b, 1});        // SET_BOAT_ANCHOR: it lies still, as one moored
            host::native(0xFA65C858D7988E0Cull, {v.a, v.b, 0, 0});     // SET_BOAT_REMAINS_ANCHORED_WHILE_PLAYER_IS_DRIVER: no, the player sails off
            if (!hooks::isOwn(v.a, v.b)) hooks::own(v.a, v.b, g_making);
            if (Lying* l = freeRow()) *l = {g_making, v, g_makingAt};
            game::logf("%08X lies in berth %d of %s", g_making, g_makingBerth + 1, kAll[g_makingAt].name);
        } else {
            g_failed = g_making, g_failedUntil = GetTickCount64() + 60000;
            game::logf("%08X could not be put in its berth at %s", g_making, kAll[g_makingAt].name);
        }
        g_making = 0, g_makingAt = g_makingBerth = -1;
        return;
    }
    if (GetTickCount64() < g_next) return;
    g_next = GetTickCount64() + 500;
    const calls::Vec p = calls::position(ped);
    const calls::Handle in = calls::vehicleOf(ped);
    // The ones put out: gone, taken by the player (then it is the one out), or far behind. A boat that is out lies in its berth again once the game has cleared it away.
    for (Lying& l : g_lying) {
        if (!l.look) continue;
        if (!calls::exists(l.boat) || (in && in == l.boat)) {  // taken: from now on it is the one out
            l = {};
            continue;
        }
        if (std::hypot(kAll[l.marina].at.x - p.x, kAll[l.marina].at.y - p.y) > kFar) dock::takeAway(l.boat), l = {};
    }
    const int at = nearest(p, kNear, owned);
    if (at < 0 || made::busy() || bring::busy() || !owned::read(base, g_all)) return;
    const marinas::Marina& m = kAll[at];
    for (int i = 0; i < g_all.count; i++) {
        const owned::Vehicle& v = g_all.all[i];
        if (!v.boat || !v.look || v.inUse() || marinas::byItem(v.garage) != at || lyingFor(v.look)) continue;
        if (v.look == g_failed && GetTickCount64() < g_failedUntil) continue;
        if (hooks::withLook(v.look, [](uint64_t a, uint64_t b) { return calls::exists({a, b}); }).a) continue;  // it is somewhere already
        const int b = berthOf(m, v.slot);
        if (b < 0) continue;
        const calls::Vec there{m.berths[b].x, m.berths[b].y, marinas::kWaterline};
        if (made::start(v.look, there, m.berths[b].heading * 0.01745329252f)) g_making = v.look, g_makingAt = at, g_makingBerth = b;
        return;  // one at a time
    }
}

void saveLoaded() {
    for (Lying& l : g_lying) l = {};
    if (g_making) made::letGo(dock::takeAway);
    g_making = 0, g_failed = 0;
}

void stop() {
    for (Lying& l : g_lying)
        if (l.look && calls::exists(l.boat)) dock::takeAway(l.boat);
    saveLoaded();
}

}  // namespace moor
