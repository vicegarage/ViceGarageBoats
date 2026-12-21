#include "bring.h"

#include <windows.h>

#include <cmath>
#include <initializer_list>

#include "dock.h"
#include "game.h"
#include "gifts.h"
#include "hooks.h"
#include "owned.h"

namespace bring {
namespace {

using calls::bits;
using calls::Handle;
using calls::two;

constexpr uint64_t kGirl = 0x6DB272CD165157FAull;  // a_f_y_aa_localsexy_swim_athletic_mid_00
constexpr float kLeaveAt = 13;                     // metres from the player where she jumps off
constexpr float kNearby = 60;                      // metres: a boat that near is not brought again
enum class Step { none, load, boat, girl, drive, out, swim };
Step g_step = Step::none;
ULONGLONG g_since = 0;  // when that step began
bool g_made = false;    // in this step
ULONGLONG g_again = 4000, g_still = 0;  // into the drive: when to tell her the way again, when the boat last moved
Handle g_boat, g_girl;
uint64_t g_model = 0;
uint32_t g_look = 0;
boats::Spot g_spot;
ULONGLONG g_told = 0;

void to(Step s) { g_step = s, g_since = GetTickCount64(), g_made = false, g_again = 4000, g_still = 0; }
bool yes(uint64_t r) { return r & 0xFF; }
bool loaded(uint64_t model) {
    if (yes(host::native(0x622A2E49ED7C4747ull, {model}))) return true;  // HAS_MODEL_LOADED
    host::native(0x9DB903CF05D701C5ull, {model, 0});                     // REQUEST_MODEL
    return false;
}
void takeAway(Handle& h, uint64_t native) {
    if (calls::exists(h)) {
        host::native(0xF7D1A79123E63D77ull, {h.a, h.b, 1, 1});  // SET_ENTITY_AS_MISSION_ENTITY
        alignas(16) uint64_t handle[2] = {h.a, h.b};
        host::native(native, {reinterpret_cast<uint64_t>(handle)});
    }
    h = {};
}
void girlAway() { takeAway(g_girl, 0x066C9A3A33F10EBFull); }  // DELETE_PED
void done(const char* why) {
    if (why) game::logf("the delivery ends: %s", why);
    girlAway();
    g_boat = {}, to(Step::none);
}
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
// One of the game's own spoken lines, the first of those that her voice has. The game knows them by a hash of the name without its last step.
constexpr uint32_t line(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) h += static_cast<uint8_t>(*s), h += h << 10, h ^= h >> 6;
    return h;
}
static_assert(line("generic_greet") == 0x9C023ECA);
void quiet(bool on) { host::native(0xAADF1C2C629B28BFull, {g_girl.a, g_girl.b, on}); }  // STOP_PED_SPEAKING
bool talks() { return yes(host::native(0x66F840526F8D374Bull, {g_girl.a, g_girl.b})); }  // IS_AMBIENT_SPEECH_PLAYING
void say(const Handle& to, std::initializer_list<const char*> lines) {
    quiet(false);
    for (const char* name : lines) {
        alignas(16) uint8_t room[0xA0] = {};
        uint8_t* s = room + 8;  // the game's scripts have their structures 8 past a multiple of 16
        const auto put = [&](int field, uint32_t v) { memcpy(s + 8 + field, &v, 4); };
        put(0x08, line(name)), put(0x10, 0xFFFFFFFF), put(0x14, 0xA7D938A5), put(0x1C, 4), put(0x20, 2), put(0x34, 2), put(0x38, 2), put(0x3C, 0x010101);
        memcpy(s + 8 + 0x24, &to, 16);  // who it is said to
        if (yes(host::native(0xD72BDB9D71FB0122ull, {g_girl.a, g_girl.b, reinterpret_cast<uint64_t>(s)}))) return game::logf("she says: %s", name);  // PLAY_PED_AMBIENT_SPEECH_NATIVE
    }
    game::logf("she has nothing to say");
}
void drive(const Handle& ped) {
    const calls::Vec p = calls::position(ped), b = calls::position(g_boat);
    const float d = std::hypot(b.x - p.x, b.y - p.y), k = d > 1 ? 7 / d : 0;
    host::native(0x9A6288581D5D55D0ull, {g_girl.a, g_girl.b, g_boat.a, g_boat.b, two(p.x + k * (b.x - p.x), p.y + k * (b.y - p.y)), bits(0), bits(12.0f), 0,
                                         g_model & 0xFFFFFFFF, 786603, bits(6.0f), bits(20.0f)});  // TASK_VEHICLE_DRIVE_TO_COORD
}

// The game's own way over the side: told to get away from where the player is she climbs the rail, jumps, swims off and goes ashore by herself. (Tasks
// with a place to go to need the walking map, which there is none of on open water.)
void getAway(const Handle& ped) {
    g_told = GetTickCount64();
    const calls::Vec p = calls::position(ped);
    host::native(0x40B49B1BA7BD7DB7ull, {g_girl.a, g_girl.b, two(p.x, p.y), bits(p.z), 0, 0});  // TASK_FLEE_COORD: from a place; from the player she would be angry with them
}

}  // namespace

bool busy() { return g_step != Step::none; }
void forget() { g_boat = g_girl = {}, g_step = Step::none; }
void stop() { girlAway(), forget(); }

const char* refusal(uint8_t* base, const Handle& ped, uint32_t look, uint32_t dollars) {
    if (g_step != Step::none && g_step != Step::swim) return "A boat is already on its way.";
    owned::Money m;
    if (dollars && (!owned::money(base, m) || m.dollars < dollars)) return "You can't afford the delivery.";
    if (const Handle out = there(look); out) {
        const calls::Vec p = calls::position(ped), b = calls::position(out);
        if (std::hypot(b.x - p.x, b.y - p.y) < kNearby && sound(out)) return "That boat is already near you.";
    }
    static boats::Spot s;  // asked for each boat in the list
    static ULONGLONG when = 0;
    if (const ULONGLONG now = GetTickCount64(); now - when > 300) when = now, s = hooks::waterByPlayer(16);
    return s.found ? "" : s.inSight ? "Look away from the water first." : "Boats only come near open water.";
}
bool order(uint8_t* base, const Handle& ped, uint64_t model, uint32_t look, uint32_t dollars) {
    const auto no = [](const char* t) { return host::subtitle(t), game::logf("Boat Hoes refuses: %s", t), false; };
    if (const char* why = refusal(base, ped, look, dollars); *why) return no(why);
    if (const Handle v = calls::vehicleOf(ped); v && hooks::lookOf(v.a, v.b) == look) return no("You are in that boat already.");
    const boats::Spot s = hooks::waterByPlayer(16);
    if (!s.found) return no("Boats only come near open water.");
    owned::Money m;
    if (dollars && (!owned::money(base, m) || !gifts::spend(calls::inventoryOf(ped), m, dollars))) return no("You don't have the money for the delivery.");
    if (const Handle old = there(look); old) dock::takeAway(old), game::logf("the boat is fetched from where it was left");
    girlAway(), dock::out(look);
    g_model = model, g_look = look, g_spot = s, g_boat = {}, to(Step::load);
    return true;
}

void frame(const Handle& ped) {
    if (g_step == Step::none) return;
    const ULONGLONG t = GetTickCount64() - g_since;
    if (g_step > Step::boat && !calls::exists(g_boat)) return done("the boat is gone");
    if (g_step > Step::girl && !calls::exists(g_girl)) return done("she is gone");
    const calls::Vec p = calls::position(ped), b = g_boat ? calls::position(g_boat) : calls::Vec{}, w = g_girl ? calls::position(g_girl) : calls::Vec{};
    switch (g_step) {
    case Step::load:
        if (const bool a = loaded(g_model), c = loaded(kGirl); a && c) return to(Step::boat);
        if (t > 15000) done("the models did not load");
        return;
    case Step::boat: {
        if (!g_made) g_made = static_cast<int32_t>(host::native(0x5649534543525631ull, {g_model, two(g_spot.x, g_spot.y), bits(.5f), bits(g_spot.heading)})) == 1;  // VISE::_CREATE_VEHICLE
        Handle v;
        // GET_CLOSEST_VEHICLE, boats too. Always with the model: without one it looks into every vehicle there, and one with somebody in it whose data
        // are not loaded makes it fail with the game's lock in its hand: the game stands still for good.
        if (g_made) v.a = host::native(0xC9BAE7E4AD0BA2FCull, {two(g_spot.x, g_spot.y), bits(0), bits(6.0f), g_model, 0x3006}, &v.b);
        if (g_made && calls::exists(v) && !hooks::isOwn(v.a, v.b) && yes(host::native(0x385DDBAAFFBA5AB1ull, {v.a, v.b, g_model}))) {
            g_boat = v;
            const bool dressed = yes(host::native(0x0BD67FB8D7739376ull, {v.a, v.b, g_look, 0, 3}));  // the saved look
            if (!hooks::isOwn(v.a, v.b)) hooks::own(v.a, v.b, g_look);
            game::logf("the boat is made at %.0f, %.0f, %.0f m away; its look: %s", g_spot.x, g_spot.y, std::hypot(g_spot.x - p.x, g_spot.y - p.y), dressed ? "yes" : "NO");
            return to(Step::girl);
        }
        if (t > 8000) host::subtitle("The boat could not be delivered."), done("the boat was not made");
        return;
    }
    case Step::girl: {
        if (!g_made) g_made = static_cast<int32_t>(host::native(0x5649534550454431ull, {kGirl, two(b.x, b.y), bits(b.z + 2), bits(g_spot.heading)})) == 1;  // VISE::_CREATE_PED
        alignas(16) uint64_t out[2] = {};
        if (g_made && yes(host::native(0x58807E9B3CC54789ull, {two(b.x, b.y), bits(b.z + 2), bits(10.0f), 1, 1, reinterpret_cast<uint64_t>(out), 0, 0, 0, 0})) && out[0] &&
            !(Handle{out[0], out[1]} == ped) && host::native(0x6DEF2C9A2589560Cull, {out[0], out[1]}) == kGirl) {  // GET_CLOSEST_PED, GET_ENTITY_MODEL
            g_girl = {out[0], out[1]};
            host::native(0x37B27ED0E86B4B03ull, {g_girl.a, g_girl.b, 1, 0});  // SET_ENTITY_VISIBLE: VISE's people come hidden
            host::native(0xF7D1A79123E63D77ull, {g_girl.a, g_girl.b, 1, 1});  // SET_ENTITY_AS_MISSION_ENTITY
            host::native(0xAADF1C2C629B28BFull, {g_girl.a, g_girl.b, 1});  // STOP_PED_SPEAKING
            host::native(0x6BF04F17565BE3E1ull, {g_girl.a, g_girl.b, 1});  // DISABLE_PED_PAIN_AUDIO
            game::logf("she is at the wheel; silent: %d", yes(host::native(0x95D3C0006CD3D2F6ull, {g_girl.a, g_girl.b})));  // IS_AMBIENT_SPEECH_DISABLED
            host::native(0x9268240B607556B2ull, {g_girl.a, g_girl.b, 1});  // SET_BLOCKING_OF_NON_TEMPORARY_EVENTS
            host::native(0x61E3F9C208A4F29Dull, {g_girl.a, g_girl.b, g_boat.a, g_boat.b, static_cast<uint64_t>(-1ll)});  // SET_PED_INTO_VEHICLE, the wheel
            drive(ped);
            return to(Step::drive);
        }
        if (t > 8000) done("she was not made");  // the boat is there all the same
        return;
    }
    case Step::drive: {
        if (t > g_again) g_again = t + 4000, drive(ped);  // the player may walk on
        if (calls::speed(g_boat) > 1 || t < 5000) g_still = t;
        const float d = std::hypot(b.x - p.x, b.y - p.y);
        if (d > 400) return done("the player is far away");
        const bool lucia = owned::whoOf(calls::inventoryOf(ped)) == 0xD058819F;
        if (!g_made && d < 24) {
            g_made = true;
            if (lucia) say(ped, {"greet_friendly_female", "greet_response_beach", "whats_up", "generic_greet"});
            else say(ped, {"greet_friendly_male", "greet_response_beach", "whats_up", "generic_greet"});
        }
        if (d > kLeaveAt && t - g_still < 3000 && t < 60000) return;
        host::native(0x5B6F41FD2C24319Eull, {g_girl.a, g_girl.b, g_boat.a, g_boat.b, 4160, 0, 0, 0, 0});  // TASK_LEAVE_VEHICLE, at once
        game::logf("she stops %.0f m from the player after %llu s", d, t / 1000);
        return to(Step::out);
    }
    case Step::out:
        if (t < 1800) return;
        if (!g_made) {
            g_made = true;
            if (owned::whoOf(calls::inventoryOf(ped)) == 0xD058819F) return say(ped, {"compliment_lucia", "thanks_friendly", "thanks_compliment", "agree_friendly"});
            return say(ped, {"compliment_jason", "thanks_friendly", "thanks_compliment", "agree_friendly"});
        }
        if (t < 2500 || (t < 7000 && talks())) return;  // she finishes what she says
        quiet(true);
        getAway(ped);
        return to(Step::swim);
    case Step::swim: {
        if (!g_made && yes(host::native(0x53BB98DC221A3EDAull, {g_girl.a, g_girl.b}))) g_made = true, game::logf("she is in the water after %.1f s", t / 1000.0f);  // IS_ENTITY_IN_WATER
        if (!g_made && GetTickCount64() - g_told > 6000) getAway(ped);
        const bool seen = yes(host::native(0x272487E09EC3EA2Aull, {g_girl.a, g_girl.b}));  // IS_ENTITY_ON_SCREEN
        const float d = std::hypot(w.x - p.x, w.y - p.y);
        if ((t > 6000 && !seen) || d > 80 || t > 90000) done("she has swum away");
        return;
    }
    default: return;
    }
}

}  // namespace bring
