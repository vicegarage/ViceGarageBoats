#include "sky.h"

#include <windows.h>

#include "crew.h"
#include "dock.h"
#include "game.h"
#include "sky_rules.h"

namespace sky {
namespace {
// What the game's _START_PLAYER_MULTI_SWITCH reads, and what the delivery app gives it (read at the call, 3 of 3 alike but for place and heading, 2026-12-26).
struct alignas(16) Way {
    float from[4], to[4];
    uint64_t kind = 0x6B13B6B43F959856ull, none = 0;
    float heading = 0;
    uint32_t unknown = 0, flags = 0x022C0000;  // it stops at three places until it is let go
};
static_assert(sizeof(Way) == 0x40);

Step g_step = Step::none;
ULONGLONG g_since = 0, g_ordered = 0;
uint32_t g_hold = 0;  // the player's hands are off while this is there, as in the delivery app
float g_yaw = 0;      // where the player looked before
calls::Handle g_old;

bool running() { return host::native(0xAD6886E212DF34E0ull, {}) & 0xFF; }  // IS_PLAYER_SWITCH_IN_PROGRESS
void goOver() { host::native(0xCDF4D1D82322E8B4ull, {}); }                 // _CLEAR_HALT_SWITCH_TO_MULTI_SECONDPART
void goOn() { host::native(0x4820097651A478B6ull, {}); }                   // _CLEAR_HALT_MULTI_FIRSTPART
void goDown() { host::native(0x05E8F916B13E5B9Full, {}); }                 // _CLEAR_HALT_AFTER_MULTI_SWITCH_LOAD
void release() {
    if (g_hold) host::native(0xB02B860C01D73770ull, {g_hold});  // _DEACTIVATE_CONTROL_REQUEST
    g_hold = 0;
}
}  // namespace

void ordered() { g_ordered = GetTickCount64(); }
void saveLoaded() { release(), g_step = Step::none, g_ordered = 0, g_old = {}; }

void look(const calls::Handle& ped, const calls::Handle& oldBoat) {
    const ULONGLONG now = GetTickCount64();
    if (g_step != Step::none || !g_ordered) return;
    Before b;
    b.ordered = now - g_ordered < 20000;
    b.phone = static_cast<int32_t>(host::native(0xA0567FFC02A30D36ull, {ped.a, ped.b})) != -1;  // _GET_MOBILE_PHONE_STATE_FOR_PED
    b.running = running();
    const calls::Handle in = calls::vehicleOf(ped);
    b.speed = calls::speed(in ? in : ped);
    if (!may(b)) return;
    const calls::Vec p = calls::position(ped);
    Way w;
    for (float(*at)[4] : {&w.from, &w.to}) (*at)[0] = p.x, (*at)[1] = p.y, (*at)[2] = p.z, (*at)[3] = 0;
    w.heading = crew::heading(ped);
    g_yaw = calls::eye().yaw;
    release(), g_hold = static_cast<uint32_t>(host::native(0xFCF521ABE199E7EFull, {0x447B6D6D, 2, 0}));  // _ADD_CONTROL_REQUEST
    host::native(0x0D8AD85198086247ull, {reinterpret_cast<uint64_t>(&w)});  // _START_PLAYER_MULTI_SWITCH
    g_step = Step::up, g_since = now, g_ordered = 0, g_old = oldBoat;
    game::logf("the old boat is in view: a look at the sky while it goes");
}

void frame(const calls::Handle& ped) {
    if (g_step == Step::none) return;
    const ULONGLONG now = GetTickCount64();
    const Step was = g_step;
    Now n;
    n.running = running(), n.since = now - g_since;
    n.up = host::native(0x2DDE16B244EC816Full, {}) & 0xFF;                       // IS_SWITCH_TO_MULTI_FIRSTPART_FINISHED
    n.state = static_cast<int32_t>(host::native(0xCED1E23992A1AA21ull, {}));  // _GET_INTER_CHARACTER_SWITCH_STATE
    const Do d = next(g_step, n);
    if (g_step != was) g_since = now;
    switch (d) {
        case Do::goOver: goOver(); break;
        case Do::takeAway:
            if (calls::exists(g_old) && !(calls::vehicleOf(ped) == g_old)) dock::takeAway(g_old), game::logf("the old boat goes back to its berth");
            host::native(0xE18B647351886512ull, {calls::two(g_yaw, 0), 0, 0, 0});  // _CAM_SET_GAMEPLAY_HEADING_AND_PITCH: it comes down looking where the player looked
            goOn();
            break;
        case Do::goDown: goDown(); break;
        case Do::letAllGo:
            goOver(), goOn(), goDown();
            game::logf("the look at the sky is not as expected (step %d, state %d, %llu ms): the camera is let go", static_cast<int>(was), n.state, n.since);
            break;
        default: break;
    }
    if (g_step == Step::none) release();
}

}  // namespace sky
