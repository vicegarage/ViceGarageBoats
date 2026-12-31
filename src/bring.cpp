#include "bring.h"

#include <windows.h>

#include <cmath>
#include <initializer_list>

#include "crew.h"
#include "dock.h"
#include "fee.h"
#include "made.h"
#include "game.h"
#include "gifts.h"
#include "haul.h"
#include "hooks.h"
#include "sky.h"
#include "owned.h"
#include "words.h"

namespace bring {
namespace {

using calls::bits;
using calls::Handle;
using calls::two;
using calls::vehiclesNear;
using crew::heading, crew::kGirl, crew::yes;

constexpr float kLeaveAt = 4;                      // metres from the player where she jumps off
constexpr float kNearby = 60;                      // metres: a boat that near is not brought again
enum class Step { none, load, boat, girl, drive, out, swim };
Step g_step = Step::none;
ULONGLONG g_since = 0;  // when that step began
bool g_made = false, g_there = false;  // in this step
bool g_byModel = false;  // the boat of this delivery is made from its model, not from its setup
ULONGLONG g_again = 4000, g_still = 0;  // into the drive: when to tell her the way again, when the boat last moved
Handle g_boat, g_girl;
uint64_t g_model = 0;
uint32_t g_look = 0;
boats::Spot g_spot;
boats::Way g_way;
float g_length = 16, g_width = 4;
int g_leg = 0, g_tries = 0;  // which corner she steers to; how often she was told to get off
boats::Point g_for;           // where the player was when the way was looked for
ULONGLONG g_told = 0;
boats::Point g_stood;  // where on the boat she was last seen to move, and when
float g_height = 0;
ULONGLONG g_moved = 0;

crew::Models g_models;
fee::Fee g_fee;
uint8_t* g_base = nullptr;  // the game's, for the bank
void to(Step s) {
    if (s == Step::none || s == Step::drive) g_models.letGo();  // all is made, or nothing will be
    g_step = s, g_since = GetTickCount64(), g_made = g_there = g_byModel = false, g_again = 4000, g_still = 0;
}
void girlAway() { crew::takeAway(g_girl, crew::kDeletePed); }  // DELETE_PED
void done(const char* why) {
    if (why) game::logf("the delivery ends: %s", why);
    girlAway();
    g_boat = {}, to(Step::none);
}
bool payBack() {  // false: nothing to pay back, or the bank did not take it (gifts::pay logs it)
    const uint32_t d = g_fee.back();
    return d && gifts::pay(g_base, d);
}
void notBrought() { host::subtitle(payBack() ? EN("The boat could not be delivered. You got your money back.") : EN("The boat could not be delivered. It is back at its marina.")); }
Handle there(uint32_t look) {  // the boat itself, when it is out somewhere
    const hooks::Twin t = hooks::withLook(look, [](uint64_t a, uint64_t b) { return calls::exists({a, b}); });
    return {t.a, t.b};
}
bool sound(const Handle& boat) {  // GET_VEHICLE_ENGINE_HEALTH, GET_IS_BOAT_CAPSIZED, _IS_BOAT_SINKING
    const uint32_t u = static_cast<uint32_t>(host::native(0xBC4DDF7E6F240053ull, {boat.a, boat.b}));
    float engine;
    memcpy(&engine, &u, 4);
    return engine > 0 && !yes(host::native(0xEE4205B1CDCE0A87ull, {boat.a, boat.b})) && !yes(host::native(0x6CD4873A6CEDFAC5ull, {boat.a, boat.b}));
}
void size(uint64_t model, float& length, float& width) {  // GET_MODEL_DIMENSIONS; it is loaded
    alignas(16) float low[4] = {}, high[4] = {};
    host::native(0x2FAB58182347222Aull, {model, reinterpret_cast<uint64_t>(low), reinterpret_cast<uint64_t>(high)});
    if (high[1] - low[1] > 1 && high[1] - low[1] < 60) length = high[1] - low[1];
    if (high[0] - low[0] > .5f && high[0] - low[0] < 20) width = high[0] - low[0];
}
// The way to the player for this boat, clear of the others that lie about.
boats::Way wayFor(const calls::Vec& p, const boats::Spot* from) {
    static hooks::Hull others[64];
    int n = 0;
    vehiclesNear(p.x, p.y, 175, [&](const Handle& h) {
        const calls::Vec v = calls::position(h);
        if (n == 64 || h == g_boat || std::fabs(v.z) > 5) return;
        const uint64_t model = host::native(0x6DEF2C9A2589560Cull, {h.a, h.b});
        hooks::Hull o{v.x, v.y, heading(h), 5, 2};
        if (model) size(model, o.length, o.width);
        others[n++] = o;
    });
    return hooks::waterByPlayer(g_length, from, g_width, others, n);
}
// The game's drivers know no way over the water: they keep off the shore by swerving, overshoot, and go back and forth. So she gets our way, corner
// by corner, and the order for boats without the game's own shore, map and road rules (stop at the end, rather forward than back): straight there.
void drive() {
    boats::Point to = g_way.at[g_leg];
    const calls::Vec b = calls::position(g_boat);
    const float speed = g_leg + 1 == g_way.count && g_way.alongside ? (g_length > 14 ? 4.f : 6.f) : g_leg && std::hypot(to.x - b.x, to.y - b.y) < g_length + 12 ? 8.f : 12.f;  // slower in the bends
    if (g_leg && g_leg + 1 == g_way.count && g_way.alongside && g_length > 10) {  // a long one stops when its bow is there: so the place is put further on
        const boats::Point& a = g_way.at[g_leg - 1];
        const float d = std::hypot(to.x - a.x, to.y - a.y), on = g_length / 2 - 3;
        if (d > 1) to = {to.x + (to.x - a.x) / d * on, to.y + (to.y - a.y) / d * on};
    }
    host::native(0xED8319C0EA379FECull, {g_girl.a, g_girl.b, g_boat.a, g_boat.b, 0, 0, 0, 0, two(to.x, to.y), bits(0), 4, bits(speed), 786603, bits(1.0f), 1 | 8 | 32 | 64});  // TASK_BOAT_MISSION: go there
}
void newWay(const calls::Vec& p, const calls::Vec& b) {  // the player has walked on
    g_for = {p.x, p.y};
    const boats::Spot from{true, b.x, b.y, heading(g_boat)};
    if (const boats::Way w = wayFor(p, &from); w.spot.found) g_way = w, g_leg = 0, drive();
}

// The game's own way over the side: told to get away from a place she climbs the rail, jumps, swims off and gets ashore by herself. (The orders to
// jump or climb do nothing on a boat, and those to go somewhere need the walking map, which there is none of on water.) What she was doing is
// ended first, and she gets the time for it: told again too soon she begins anew each time. From a place, not from the player: she would be
// angry with them. From before the bow first, so that the stern is the way out, which looks best; then from either side, and from the stern.
void getAway() {
    g_told = GetTickCount64();
    const calls::Vec b = calls::position(g_boat), w = calls::position(g_girl);
    const float h = heading(g_boat), sx = std::cos(h), sy = std::sin(h), away = g_length / 2 + 4;
    g_stood = {w.x - b.x, w.y - b.y}, g_height = w.z - b.z, g_moved = g_told;
    const bool right = (w.x - b.x) * sx + (w.y - b.y) * sy > 0;
    const int n = g_tries++, k = n < 3 ? 0 : n % 4;  // three times by the stern before anything else
    const float side = k == 1 ? (right ? -8.f : 8.f) : k == 2 ? (right ? 8.f : -8.f) : 0, ahead = k == 0 ? away : k == 3 ? -away : 0;
    host::native(0xE9500D321E10C3EDull, {g_girl.a, g_girl.b, 1, 0});  // CLEAR_PED_TASKS
    host::native(0x40B49B1BA7BD7DB7ull, {g_girl.a, g_girl.b, two(b.x + side * sx - ahead * sy, b.y + side * sy + ahead * sx), bits(b.z + 1), 0, 0});  // TASK_FLEE_COORD
}

}  // namespace

static bool g_byRoad = false;
bool byRoad() { return g_byRoad; }
bool busy() { return g_step != Step::none || haul::busy(); }
void forget() {
    made::letGo(dock::takeAway);  // another save: whoever began it
    g_models.letGo(), g_boat = g_girl = {}, g_step = Step::none, g_fee.brought(), haul::forget();
}
void stop() { haul::stop(), girlAway(), forget(); }

const char* refusal(uint8_t* base, const Handle& ped, uint64_t model, uint32_t look, uint32_t dollars) {
    if ((g_step != Step::none && g_step != Step::swim) || (haul::busy() && !haul::waiting())) return EN("A boat is already on its way.");
    owned::Money m;
    if (dollars && (!owned::money(base, m) || m.dollars < dollars)) {
        static ULONGLONG said = 0;  // asked for each boat in the list
        if (GetTickCount64() - said > 5000) said = GetTickCount64(), game::logf("the delivery is refused: money %s, $%llu in %d stacks", owned::money(base, m) ? "read" : "NOT FOUND", static_cast<unsigned long long>(m.dollars), m.count);
        return EN("You can't afford the delivery.");
    }
    if (const Handle out = there(look); out) {
        const calls::Vec p = calls::position(ped), b = calls::position(out);
        if (std::hypot(b.x - p.x, b.y - p.y) < kNearby && sound(out)) return EN("That boat is already near you.");
    }
    static boats::Spot s;  // asked for each boat in the list
    static ULONGLONG when = 0;
    if (const ULONGLONG now = GetTickCount64(); now - when > 300) when = now, s = hooks::waterByPlayer(16).spot;
    if (g_byRoad = !s.found && !s.inSight; g_byRoad) return haul::refusal(ped, model);
    return s.found ? "" : EN("Look away from the water first.");
}
bool order(uint8_t* base, const Handle& ped, uint64_t model, uint32_t look, uint32_t dollars) {
    const auto no = [](const char* t) { return host::subtitle(t), game::logf("Boat Hoes refuses: %s", t), false; };
    if (const char* why = refusal(base, ped, model, look, dollars); *why) return no(why);
    if (const Handle v = calls::vehicleOf(ped); v && hooks::lookOf(v.a, v.b) == look) return no(EN("You are in that boat already."));
    const auto fetch = [&] {
        if (const Handle old = there(look); old) dock::takeAway(old), game::logf("the boat is fetched from where it was left");
        girlAway(), dock::out(look), sky::ordered();
    };
    const bool other = haul::waiting();  // it gives way to this one, as soon as it is sure that this one comes
    const auto pay = [&] {
        if (other && payBack()) host::subtitle(EN("Your other order is cancelled. You got your money back."));
        owned::Money m;
        if (dollars && !(owned::money(base, m) && gifts::spend(calls::inventoryOf(ped), m, dollars))) return false;
        return g_base = base, g_fee.paid(dollars), true;
    };
    if (g_byRoad) {
        if (!haul::order(ped, model, look)) return false;
        if (!pay()) return haul::cancel(), no(EN("You don't have the money for the delivery."));
        return fetch(), true;
    }
    LARGE_INTEGER t0, t1, f;
    QueryPerformanceFrequency(&f), QueryPerformanceCounter(&t0);
    const boats::Way way = hooks::waterByPlayer(16);
    QueryPerformanceCounter(&t1);
    const boats::Spot s = way.spot;
    game::logf("the way over the water: %s, %d corners, %.2f ms", s.found ? "found" : "none", way.count, (t1.QuadPart - t0.QuadPart) * 1000.0 / f.QuadPart);
    if (!s.found) return no(EN("Boats only come near open water."));
    if (other) haul::cancel();
    if (!pay()) return no(EN("You don't have the money for the delivery."));
    fetch();
    g_model = model, g_look = look, g_spot = s, g_way = way, g_leg = g_tries = 0, g_length = 16, g_boat = {}, to(Step::load);
    const calls::Vec p = calls::position(ped);
    g_for = {p.x, p.y};
    return true;
}

void frame(const Handle& ped) {
    haul::frame(ped);
    if (const haul::Result r = haul::result(); r == haul::Result::brought) g_fee.brought();
    else if (r == haul::Result::back) notBrought();
    if (g_step == Step::none) return;
    const ULONGLONG t = GetTickCount64() - g_since;
    if (g_step > Step::boat && !calls::exists(g_boat)) {
        if (g_step < Step::out) notBrought();
        return done("the boat is gone");
    }
    if (g_step > Step::girl && !calls::exists(g_girl)) return done("she is gone");
    const calls::Vec p = calls::position(ped), b = g_boat ? calls::position(g_boat) : calls::Vec{}, w = g_girl ? calls::position(g_girl) : calls::Vec{};
    switch (g_step) {
    case Step::load:
        if (g_models.ready({g_model, kGirl})) {
            size(g_model, g_length, g_width);
            if (const boats::Way way = wayFor(p, nullptr); way.spot.found) g_way = way, g_spot = way.spot, g_for = {p.x, p.y};  // a small one gets closer
            game::logf("%.1f x %.1f m long; it is to stop %s, %.0f m from the player", g_length, g_width, g_way.alongside ? "alongside" : "off the shore", std::hypot(g_way.at[g_way.count - 1].x - p.x, g_way.at[g_way.count - 1].y - p.y));
            return to(Step::boat);
        }
        if (t > 15000) notBrought(), done("the models did not load");
        return;
    case Step::boat: {
        // Made from its saved setup, as the game's delivery makes a car; only when that cannot start, from the model and dressed (its random extras stay then).
        Handle v;
        bool dressed = false;
        if (!g_made && !g_byModel) {
            if (made::busy()) return;  // a boat being put in its berth: a few frames
            const calls::Vec at{g_spot.x, g_spot.y, .5f};
            g_made = made::start(g_look, at, g_spot.heading), g_byModel = !g_made;
        }
        if (g_made && !g_byModel) {
            const int r = made::poll(v);
            if (r < 0) g_made = false, g_byModel = true, v = {};
            dressed = r > 0;
        }
        if (g_byModel) {
            if (!g_made) g_made = static_cast<int32_t>(host::native(0x5649534543525631ull, {g_model, two(g_spot.x, g_spot.y), bits(.5f), bits(g_spot.heading)})) == 1;  // VISE::_CREATE_VEHICLE
            if (g_made) vehiclesNear(g_spot.x, g_spot.y, 6, [&](const Handle& h) {
                if (!v && !hooks::isOwn(h.a, h.b) && host::native(0x6DEF2C9A2589560Cull, {h.a, h.b}) == g_model) v = h;  // GET_ENTITY_MODEL
            });
            if (v && !(calls::exists(v) && !hooks::isOwn(v.a, v.b) && yes(host::native(0x385DDBAAFFBA5AB1ull, {v.a, v.b, g_model})))) v = {};
            if (v) dressed = yes(host::native(0x0BD67FB8D7739376ull, {v.a, v.b, g_look, 0, 3}));  // the saved look
        }
        if (v && calls::exists(v)) {
            g_boat = v;
            host::native(0x1BB2A2C634077DA9ull, {v.a, v.b, 0});  // SET_VEHICLE_CAN_BE_USED_BY_FLEEING_PEDS: she would drive off with it again
            if (!hooks::isOwn(v.a, v.b)) hooks::own(v.a, v.b, g_look);
            dock::pulseIcon();
            game::logf("the boat is made at %.0f, %.0f, %.0f m away; its look: %s", g_spot.x, g_spot.y, std::hypot(g_spot.x - p.x, g_spot.y - p.y), dressed ? "yes" : "NO");
            return to(Step::girl);
        }
        if (t > 12000 && !made::busy()) notBrought(), done("the boat was not made");
        return;
    }
    case Step::girl: {
        if (crew::makeGirl(g_girl, {b.x, b.y, b.z + 2}, g_spot.heading, g_made)) {
            host::native(0x61E3F9C208A4F29Dull, {g_girl.a, g_girl.b, g_boat.a, g_boat.b, static_cast<uint64_t>(-1ll)});  // SET_PED_INTO_VEHICLE, the wheel
            drive();
            return to(Step::drive);
        }
        if (t > 8000) done("she was not made");  // the boat is there all the same
        return;
    }
    case Step::drive: {
        if (t > g_again && !g_there) {
            g_again = t + 4000;
            if (std::hypot(p.x - g_for.x, p.y - g_for.y) > 15) newWay(p, b);
        }
        const float left = std::hypot(g_way.at[g_leg].x - b.x, g_way.at[g_leg].y - b.y);
        if (left < (g_length > 14 ? 15.f : 11.f) && g_leg + 1 < g_way.count && !g_there) g_leg++, drive();
        const bool there = g_leg + 1 == g_way.count && t > 5000 &&
                           (g_way.alongside && g_leg ? boats::arrived(g_way.at[g_leg - 1], g_way.at[g_leg], b.x, b.y, calls::speed(g_boat), g_length) : left < 5);
        if (calls::speed(g_boat) > 1 || t < 5000) g_still = t;
        const float d = std::hypot(b.x - p.x, b.y - p.y);
        if (d > 400) {  // not brought: it goes back to its berth, as by road
            dock::takeAway(g_boat), dock::out(0), notBrought();
            return done("the player is far away");
        }
        if (!g_made && d < 24) {
            g_made = true;
            crew::hello(g_girl, ped);
        }
        static ULONGLONG since = 0;  // it is there; she gets up when it lies still
        if (there || d <= kLeaveAt) {
            if (!g_there) {
                g_there = true, since = GetTickCount64();
                host::native(0x61CD95DFD9F4170Full, {g_boat.a, g_boat.b, bits(g_way.alongside ? 2.0f : 5.0f), 2, 0, 0});  // BRING_VEHICLE_TO_HALT: within so many m, for 2 s
            }
        }
        if (g_there ? calls::speed(g_boat) > 1.5f && GetTickCount64() - since < 5000 : t - g_still < 3000 && t < 60000) return;
        host::native(0x5B6F41FD2C24319Eull, {g_girl.a, g_girl.b, g_boat.a, g_boat.b, 4160, 0, 0, 0, 0});  // TASK_LEAVE_VEHICLE, at once
        game::logf("she stops %.0f m from the player after %llu s, corner %d of %d, %.0f m before it, speed %.1f", d, t / 1000, g_leg + 1, g_way.count, left, calls::speed(g_boat));
        g_fee.brought();
        return to(Step::out);
    }
    case Step::out:
        if (t < 1500 || (t < 5000 && crew::talks(g_girl))) return;  // she stands up, and finishes what she says
        crew::quiet(g_girl, true);
        getAway();
        return to(Step::swim);
    case Step::swim: {
        if (const Handle in = calls::vehicleOf(g_girl); in && t > 3000 && GetTickCount64() - g_told > 3000) {  // whatever she got into: out of it
            g_told = GetTickCount64();
            game::logf("she sat in a vehicle again");
            host::native(0x5B6F41FD2C24319Eull, {g_girl.a, g_girl.b, in.a, in.b, 4160, 0, 0, 0, 0});  // TASK_LEAVE_VEHICLE
            return;
        }
        const float h = heading(g_boat), dx = w.x - b.x, dy = w.y - b.y;
        const float right = dx * std::cos(h) + dy * std::sin(h), behind = dx * std::sin(h) - dy * std::cos(h);
        const float edge = g_width / 2 - std::fabs(right), stern = g_length / 2 - behind;  // m to the side, to the stern
        if (!g_made && (yes(host::native(0x53BB98DC221A3EDAull, {g_girl.a, g_girl.b})) || edge < -1.2f || stern < -1.2f)) {  // IS_ENTITY_IN_WATER, or on the dock
            g_made = true;
            game::logf("she is in the water after %.1f s, told %d times, %s", t / 1000.0f, g_tries, stern < edge ? "over the stern" : "over the side");
        }
        // Told again only when she stands still: some climb over seats first, and would begin anew.
        if (const boats::Point on{w.x - b.x, w.y - b.y}; std::hypot(on.x - g_stood.x, on.y - g_stood.y) > .3f || std::fabs(w.z - b.z - g_height) > .3f)
            g_stood = on, g_height = w.z - b.z, g_moved = GetTickCount64();
        if (!g_made && (GetTickCount64() - g_moved > 2500 || GetTickCount64() - g_told > 15000))
            game::logf("she is still on the boat, %.1f m from its middle", std::hypot(w.x - b.x, w.y - b.y)), getAway();
        const bool seen = yes(host::native(0x272487E09EC3EA2Aull, {g_girl.a, g_girl.b}));  // IS_ENTITY_ON_SCREEN
        const float d = std::hypot(w.x - p.x, w.y - p.y);
        if ((t > 6000 && !seen) || d > 80 || t > 90000) done("she has swum away");
        return;
    }
    default: return;
    }
}

}  // namespace bring
