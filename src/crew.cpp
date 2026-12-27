#include "crew.h"

#include <initializer_list>

#include "game.h"
#include "owned.h"

namespace crew {

using calls::bits;
using calls::Handle;
using calls::two;

void takeAway(Handle& h, uint64_t native) {
    if (calls::exists(h)) {
        host::native(0xF7D1A79123E63D77ull, {h.a, h.b, 1, 1});  // SET_ENTITY_AS_MISSION_ENTITY
        alignas(16) uint64_t handle[2] = {h.a, h.b};
        host::native(native, {reinterpret_cast<uint64_t>(handle)});
    }
    h = {};
}
void toWorld(Handle& h, bool person) {
    if (calls::exists(h)) {
        alignas(16) uint64_t handle[2] = {h.a, h.b};
        host::native(person ? 0xC9AB631CDA6A22BDull : 0xBE729DC69D64058Bull, {reinterpret_cast<uint64_t>(handle)});  // SET_PED_ or SET_VEHICLE_AS_NO_LONGER_NEEDED
    }
    h = {};
}

bool makeGirl(Handle& girl, const calls::Vec& at, float heading, bool& asked) {
    if (!asked) asked = static_cast<int32_t>(host::native(0x5649534550454431ull, {kGirl, two(at.x, at.y), bits(at.z), bits(heading)})) == 1;  // VISE::_CREATE_PED
    alignas(16) uint64_t out[2] = {};
    if (!asked || !yes(host::native(0x58807E9B3CC54789ull, {two(at.x, at.y), bits(at.z), bits(10.0f), 1, 1, reinterpret_cast<uint64_t>(out), 0, 0, 0, 0})) || !out[0] ||
        Handle{out[0], out[1]} == calls::player() || host::native(0x6DEF2C9A2589560Cull, {out[0], out[1]}) != kGirl) return false;  // GET_CLOSEST_PED, GET_ENTITY_MODEL
    girl = {out[0], out[1]};
    host::native(0x37B27ED0E86B4B03ull, {girl.a, girl.b, 1, 0});  // SET_ENTITY_VISIBLE: VISE's people come hidden
    host::native(0xF7D1A79123E63D77ull, {girl.a, girl.b, 1, 1});  // SET_ENTITY_AS_MISSION_ENTITY
    quiet(girl, true);
    host::native(0x6BF04F17565BE3E1ull, {girl.a, girl.b, 1});  // DISABLE_PED_PAIN_AUDIO
    game::logf("she is at the wheel; silent: %d", yes(host::native(0x95D3C0006CD3D2F6ull, {girl.a, girl.b})));  // IS_AMBIENT_SPEECH_DISABLED
    host::native(0x9268240B607556B2ull, {girl.a, girl.b, 1});  // SET_BLOCKING_OF_NON_TEMPORARY_EVENTS
    return true;
}

// One of the game's own spoken lines, the first of those that her voice has. The game knows them by a hash of the name without its last step.
static constexpr uint32_t line(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) h += static_cast<uint8_t>(*s), h += h << 10, h ^= h >> 6;
    return h;
}
static_assert(line("generic_greet") == 0x9C023ECA);
void quiet(const Handle& girl, bool on) { host::native(0xAADF1C2C629B28BFull, {girl.a, girl.b, on}); }  // STOP_PED_SPEAKING
bool talks(const Handle& girl) { return yes(host::native(0x66F840526F8D374Bull, {girl.a, girl.b})); }  // IS_AMBIENT_SPEECH_PLAYING
static void say(const Handle& girl, const Handle& to, std::initializer_list<const char*> lines) {
    quiet(girl, false);
    for (const char* name : lines) {
        alignas(16) uint8_t room[0xA0] = {};
        uint8_t* s = room + 8;  // the game's scripts have their structures 8 past a multiple of 16
        const auto put = [&](int field, uint32_t v) { memcpy(s + 8 + field, &v, 4); };
        put(0x08, line(name)), put(0x10, 0xFFFFFFFF), put(0x14, 0xA7D938A5), put(0x1C, 4), put(0x20, 2), put(0x34, 2), put(0x38, 2), put(0x3C, 0x010101);
        memcpy(s + 8 + 0x24, &to, 16);  // who it is said to
        if (yes(host::native(0xD72BDB9D71FB0122ull, {girl.a, girl.b, reinterpret_cast<uint64_t>(s)}))) return game::logf("she says: %s", name);  // PLAY_PED_AMBIENT_SPEECH_NATIVE
    }
    game::logf("she has nothing to say");
}
void hello(const Handle& girl, const Handle& player) {
    const bool lucia = owned::whoOf(calls::inventoryOf(player)) == 0xD058819F;
    if (lucia) say(girl, player, {"greet_friendly_female", "greet_response_beach", "whats_up", "generic_greet"});
    else say(girl, player, {"greet_friendly_male", "greet_response_beach", "whats_up", "generic_greet"});
}

}  // namespace crew
