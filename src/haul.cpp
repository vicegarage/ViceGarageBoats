#include "haul.h"

#include <windows.h>

#include <cmath>
#include <utility>

#include "crew.h"
#include "dock.h"
#include "game.h"
#include "haul_job.h"
#include "hooks.h"
#include "made.h"
#include "paints.h"
#include "road_rules.h"
#include "shops.h"
#include "wrap.h"
#include "words.h"

namespace haul {
namespace {

using calls::bits;
using calls::Handle;
using calls::two;
using calls::Vec;
using crew::yes;
using road::Point;

constexpr uint64_t kTruck = 0x8F3AF4A6D6096AE5ull;  // the Bison 3800, with twin rear wheels
constexpr uint32_t kHitchItem = 0xA90AD950;         // bison3800_towbar_offr_01, from the off-road shop: without it the truck has no hook
constexpr const paints::Colour& kPink = paints::kColours[156];
constexpr uint32_t kPaints[] = {kPink.item[0], kPink.item[1], paints::kTypes[0].item[0]};  // its body
constexpr float kStern[] = {5.6f, 7.9f, 9.8f, 13.3f, 2.5f};  // m from a trailer's own point to the stern of the longest boat it takes (measured, stands_test.cpp)
constexpr float kSpeed = 14, kHello = 18;           // m/s; m from her where the player is greeted
constexpr uint32_t kStyle = 786603;                 // keeps to the lanes and lights, goes round what stands in the way

enum class Step { none, load, later, truck, trailer, hook, boat, girl, drive, wait, off, gone };
constexpr const char* kStepName[] = {"none", "load", "later", "truck", "trailer", "hook", "boat", "girl", "drive", "wait", "off", "gone"};
Step g_step = Step::none;
ULONGLONG g_since = 0, g_moved = 0, g_told = 0;  // when the step began; when the truck last moved; when she was last told where to go
ULONGLONG g_onward = 0;                          // when it last got anywhere: in a jam it goes to and fro on the spot (seen 2026-12-25)
Point g_mark, g_for;                             // where the truck last got to; where the player was when the place to stop was looked for
ULONGLONG g_looked = 0;                          // when that was
bool g_asked = false;                            // in this step
int g_tries = 0;                                 // how often it was brought anew
Handle g_truck, g_trailer, g_boat, g_girl;
Job g_job;
bool g_parking = false;

// The trailers left with a player's boat: one goes when its boat is gone or has left it, not before the player's eyes and not from their hook.
struct Left { Handle trailer, boat; };
Left g_left[8];

uint64_t trailerModel(int kind) { return shops::kTrailers[kind].model; }
crew::Models g_models;
Result g_result = Result::none;
void to(Step s) {
    if (s == Step::none || s == Step::later || s == Step::drive) g_models.letGo();  // all is made, or nothing will be
    g_step = s, g_since = GetTickCount64(), g_asked = false;
}
Point at(const Handle& h) { const Vec p = calls::position(h); return {p.x, p.y, p.z}; }
bool tied(const Handle& h) { return yes(host::native(0x40A63F48119529C5ull, {h.a, h.b})); }            // IS_ENTITY_ATTACHED
bool towing(const Handle& v) { return yes(host::native(0xC427798F0A4DD78Dull, {v.a, v.b})); }          // IS_VEHICLE_ATTACHED_TO_TRAILER
bool towed(const Handle& trailer) { return yes(host::native(0x1595C752D7F33290ull, {trailer.a, trailer.b})); }  // _IS_TRAILER_ATTACHED
bool onScreen(const Handle& h) { return calls::exists(h) && yes(host::native(0x272487E09EC3EA2Aull, {h.a, h.b})); }
bool anySeen() { return onScreen(g_truck) || onScreen(g_trailer) || onScreen(g_boat); }
void hold(const Handle& h, bool on) { host::native(0x294E68AB82610485ull, {h.a, h.b, on}); }          // FREEZE_ENTITY_POSITION
void selfTying(const Handle& v, bool on) { host::native(0xE326BD21AFECAB6Aull, {v.a, v.b, on, on}); }  // SET_VEHICLE_AUTOMATICALLY_ATTACHES, also without the player at the wheel
void put(const Handle& h, const Point& p, float heading) { host::native(0xA3DF0FC3F6E71CA9ull, {h.a, h.b, two(p.x, p.y), bits(p.z), bits(heading), 0, 0, 0}); }  // coords and heading
bool bone(const Handle& v, uint32_t name, Point& out) {
    const int32_t i = static_cast<int32_t>(host::native(0x3893EDB145357016ull, {v.a, v.b, name}));  // GET_ENTITY_BONE_INDEX_BY_NAME
    if (i < 0) return false;
    uint64_t z = 0;
    const uint64_t xy = host::native(0xCB97E35A7D305AF1ull, {v.a, v.b, static_cast<uint64_t>(i)}, &z);  // GET_WORLD_POSITION_OF_ENTITY_BONE
    memcpy(&out.x, &xy, 4), memcpy(&out.y, reinterpret_cast<const char*>(&xy) + 4, 4), memcpy(&out.z, &z, 4);
    return true;
}
constexpr uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) h += static_cast<uint8_t>(*s), h += h << 10, h ^= h >> 6;
    return h += h << 3, h ^= h >> 11, h + (h << 15);
}
void size(uint64_t model, float (&low)[4], float (&high)[4]) {  // GET_MODEL_DIMENSIONS; it is loaded
    host::native(0x2FAB58182347222Aull, {model, reinterpret_cast<uint64_t>(low), reinterpret_cast<uint64_t>(high)});
}

// The game's roads.
struct Roads : road::World {
    boats::Eye eye;
    std::vector<road::Box> cars;
    Roads(const Point& player, bool vehicles) : eye(calls::eye()) {
        if (!vehicles) return;
        calls::vehiclesNear(player.x, player.y, 250, [&](const Handle& h) {
            if (h == g_truck || h == g_trailer || h == g_boat || calls::speed(h) > 1) return;
            const uint64_t model = host::native(0x6DEF2C9A2589560Cull, {h.a, h.b});
            alignas(16) float low[4] = {}, high[4] = {};
            if (model) size(model, low, high);
            const float length = high[1] - low[1], width = high[0] - low[0];
            cars.push_back({at(h), crew::heading(h), length > 1 && length < 40 ? length / 2 : 2.5f, width > .5f && width < 15 ? width / 2 : 1.f});
        }, player.z);
    }
    bool node(const Point& from, Point& p, float& heading) const override {
        alignas(16) float h[4] = {}, q[4] = {};
        alignas(16) int32_t lanes[4] = {};
        const uint32_t id = static_cast<uint32_t>(host::native(0x58088992BEEB1557ull, {two(from.x, from.y), bits(from.z), 1, reinterpret_cast<uint64_t>(h), reinterpret_cast<uint64_t>(lanes), 0, bits(3.f), 0}));  // GET_NTH_CLOSEST_VEHICLE_NODE_ID_WITH_HEADING
        if (id == 0xFFFFFFFF) return false;
        host::native(0xDB211E0471728D00ull, {id, reinterpret_cast<uint64_t>(q)});  // GET_VEHICLE_NODE_POSITION
        p = {q[0], q[1], q[2]}, heading = h[0];
        return true;
    }
    bool curb(const Point& p, float heading, Point& out) const override {
        alignas(16) float q[4] = {}, more[4] = {};
        const bool ok = yes(host::native(0xDDEDEFC91E014B73ull, {two(p.x, p.y), bits(p.z), bits(heading), reinterpret_cast<uint64_t>(q), reinterpret_cast<uint64_t>(more)}));  // _GET_POSITION_BY_SIDE_OF_ROAD_USING_HEADING
        out = {q[0], q[1], q[2]};
        return ok;
    }
    bool busy(const Point& p) const override {
        alignas(16) float h[4] = {};
        alignas(16) int32_t lanes[4] = {}, kind[4] = {};
        const uint32_t id = static_cast<uint32_t>(host::native(0x58088992BEEB1557ull, {two(p.x, p.y), bits(p.z), 1, reinterpret_cast<uint64_t>(h), reinterpret_cast<uint64_t>(lanes), 0, bits(3.f), 0}));
        if (id == 0xFFFFFFFF) return false;
        host::native(0xFBB64A2F78B3A94Cull, {id, reinterpret_cast<uint64_t>(kind)});  // _GET_VEHICLE_NODE_TYPE: 2 on highways and wide through roads, 1, 3 and 4 on lots, side streets and streets (seen 2026-12-25)
        return kind[0] == 2;
    }
    bool solid(const Point& p) const override { return hooks::hitBetween(p.x, p.y, p.z + 3.2f, p.z + .7f); }
    bool taken(const road::Box& b) const override {
        for (const road::Box& c : cars)
            if (road::meet(b, c)) return true;
        return false;
    }
    bool seen(const Point& p, float radius) const override { return boats::inView(eye, p.x, p.y, radius); }
};
road::Plan look(const Handle& ped, const road::Rig& rig) {
    LARGE_INTEGER a, b, f;
    QueryPerformanceFrequency(&f), QueryPerformanceCounter(&a);
    const Point p = at(ped);
    const road::Plan plan = road::plan(Roads(p, true), p, rig);
    g_for = p, g_looked = GetTickCount64();
    QueryPerformanceCounter(&b);
    static constexpr const char* kWhy[] = {"", "no road", "no room", "no way there"};
    if (plan.found) game::logf("by road: it stops at %.1f, %.1f, %.0f m from the player, and starts %.0f m up the road at %.1f, %.1f (%.1f ms)", plan.stop.at.x, plan.stop.at.y, road::apart(plan.stop.at, p), plan.way, plan.start.at.x, plan.start.at.y, (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart);
    else game::logf("by road: %s (%.1f ms)", kWhy[static_cast<int>(plan.why)], (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart);
    return plan;
}
const char* said(road::Why why) {
    return why == road::Why::noRoad ? EN("No road near you for the truck.") : EN("No room near you for the truck and trailer.");
}

// The truck and the trailer, made as this script's own, so that they can be taken away again. True once it is there.
bool make(Handle& out, uint64_t model, const Point& p, float heading) {
    if (!g_asked) return !made::busy() && (g_asked = made::startModel(model, {p.x, p.y, p.z}, heading)), false;
    Handle v;
    const int r = made::poll(v);
    if (r < 0) g_asked = false;  // once more, until the step takes too long
    if (r < 1) return false;
    out = v;
    host::native(0xF7D1A79123E63D77ull, {v.a, v.b, 1, 1});  // SET_ENTITY_AS_MISSION_ENTITY
    return true;
}

void remember() {
    for (Left& l : g_left)
        if (!calls::exists(l.trailer)) return void(l = {g_trailer, g_boat});
    g_left[0] = {g_trailer, g_boat};
}
void letGo() {
    if (!calls::exists(g_truck)) return;
    selfTying(g_truck, false);
    if (towing(g_truck)) host::native(0xC2AA01AE86445C34ull, {g_truck.a, g_truck.b});  // DETACH_VEHICLE_FROM_TRAILER
}
void truckAway() { crew::takeAway(g_girl, crew::kDeletePed), crew::takeAway(g_truck, crew::kDeleteVehicle); }
void allAway() {  // the boat is in its berth all the while: that is where it is again
    letGo();
    if (g_asked) made::letGo(dock::takeAway);  // one just being made
    if (calls::exists(g_boat)) dock::takeAway(g_boat);
    if (calls::exists(g_trailer)) {
        Handle t = g_trailer;
        dock::takeAway(t);
    }
    truckAway(), g_boat = g_trailer = {};
}
void end(const char* why) {
    game::logf("the delivery by road ends: %s", why);
    g_truck = g_trailer = g_boat = g_girl = {};
    to(Step::none);
}
void fail(const char* why) {
    game::logf("the delivery by road fails in \"%s\": %s", kStepName[static_cast<int>(g_step)], why);
    allAway(), dock::out(0);
    g_result = Result::back;  // bring.cpp tells the player
    end(why);
}
void again(const Handle& ped, const char* why) {
    game::logf("the truck is brought anew: %s", why);
    if (++g_tries > 2) return fail("it did not get through");
    allAway();
    g_job.plan = look(ped, g_job.rig);
    if (!g_job.plan.found) return fail(said(g_job.plan.why));
    to(Step::load);
}
void drive() {
    g_told = GetTickCount64();
    const Point& p = g_job.plan.stop.at;
    host::native(0x9A6288581D5D55D0ull, {g_girl.a, g_girl.b, g_truck.a, g_truck.b, two(p.x, p.y), bits(p.z), bits(kSpeed), 0, kTruck & 0xFFFFFFFF, kStyle, bits(4.f), bits(20.f)});  // TASK_VEHICLE_DRIVE_TO_COORD
}

// On its place on the trailer, and tied to it by the game's own call. Left to itself the game ties a boat that comes down there, but not so far from the player: there it
// hangs asleep.
void tie() {
    const float h = crew::heading(g_trailer);
    const Point p = at(g_trailer), q = road::go(p, h, g_job.hitch->ahead);
    put(g_boat, {q.x, q.y, p.z + g_job.hitch->up + .05f}, h);
    host::native(0x239E7047ECACEBD3ull, {g_boat.a, g_boat.b, g_trailer.a, g_trailer.b, 0});  // ATTACH_VEHICLE_ON_TO_TRAILER: there in the next frame
    g_told = GetTickCount64();
}

void leftOnes(const Handle& ped) {
    static ULONGLONG next = 0;
    if (GetTickCount64() < next) return;
    next = GetTickCount64() + 1000;
    const Point p = at(ped);
    for (Left& l : g_left) {
        if (!l.trailer) continue;
        if (!calls::exists(l.trailer)) { l = {}; continue; }
        if (calls::exists(l.boat) && road::apart(at(l.boat), at(l.trailer)) < 12) continue;
        if (towed(l.trailer) || onScreen(l.trailer) || road::apart(at(l.trailer), p) < 60) continue;
        dock::takeAway(l.trailer), l = {};
        game::logf("an empty trailer is taken away");
    }
}

}  // namespace

bool fits(uint64_t model) { return stands::hitchOf(model) != nullptr; }
bool busy() { return g_step != Step::none && g_step != Step::gone; }
bool waiting() { return g_step == Step::later; }
Result result() { return std::exchange(g_result, Result::none); }
void cancel() { if (g_step == Step::load || waiting()) to(Step::none); }
void forget() { g_models.letGo(), g_truck = g_trailer = g_boat = g_girl = {}, g_step = Step::none, g_tries = 0, g_result = Result::none, wrap::forget(); for (Left& l : g_left) l = {}; }
void stop() {
    if (busy()) allAway();
    else truckAway();
    for (Left& l : g_left) crew::toWorld(l.trailer, false);
    wrap::stop();
    forget();
}

const char* refusal(const Handle& ped, uint64_t model) {
    if (!fits(model)) return EN("Doesn't fit a trailer: only delivered near water.");
    static bool road = false;
    static ULONGLONG when = 0;
    if (const ULONGLONG now = GetTickCount64(); now - when > 1000) {
        when = now;
        const Point p = at(ped);
        Point q;
        float h = 0;
        road = Roads(p, false).node(p, q, h) && road::apart(p, q) < road::kReach && std::fabs(p.z - q.z) < 12;
    }
    return road ? "" : said(road::Why::noRoad);
}
bool order(const Handle& ped, uint64_t model, uint32_t look_) {
    if (busy() && !waiting()) return false;
    if (g_step == Step::gone) crew::toWorld(g_girl, true), crew::toWorld(g_truck, false), end("another boat was ordered");
    if (!stands::hitchOf(model)) return false;
    road::Why why = road::Why::noRoad;
    const auto where = [&](const road::Rig& rig) { const road::Plan p = look(ped, rig); return why = p.why, p; };
    if (!take(g_job, model, look_, kStern, where)) return host::subtitle(said(why)), false;
    g_tries = 0;
    to(Step::load);
    return true;
}

void frame(const Handle& ped) {
    leftOnes(ped), wrap::frame();
    if (g_step == Step::none) return;
    const ULONGLONG now = GetTickCount64(), t = now - g_since;
    const Point me = at(ped);
    const float h = g_job.plan.start.heading;
    if (g_step > Step::truck && g_step < Step::drive && !calls::exists(g_truck)) return fail("the truck is gone");
    if (g_step > Step::trailer && g_step < Step::drive && !calls::exists(g_trailer)) return fail("the trailer is gone");
    switch (g_step) {
    case Step::load: {
        if (g_models.ready({kTruck, trailerModel(g_job.hitch->trailer), crew::kGirl, g_job.model})) return to(Step::truck);
        if (t > 15000) fail("the models did not load");
        return;
    }
    case Step::later: {  // the player is on the move: she comes to where they stop
        const Handle in = calls::vehicleOf(ped);
        if (calls::speed(in ? in : ped) > 8) g_since = now;
        if (t < 2000 || now - g_looked < 3000) return;
        if (g_job.plan = look(ped, g_job.rig); g_job.plan.found) return g_tries = 0, to(Step::load);
        if (t > 60000) fail(said(g_job.plan.why));
        return;
    }
    case Step::truck:
        if (make(g_truck, kTruck, {g_job.plan.start.at.x, g_job.plan.start.at.y, g_job.plan.start.at.z + 1}, h)) {
            host::native(0xF8D9720AB9633C40ull, {g_truck.a, g_truck.b, kHitchItem});  // _ADD_MOD_ITEM_TO_VEHICLE
            for (const uint32_t p : kPaints) host::native(0xF8D9720AB9633C40ull, {g_truck.a, g_truck.b, p});
            host::native(0x116EA2F58A73CB9Full, {g_truck.a, g_truck.b, 0});  // SET_VEHICLE_DIRT_LEVEL
            wrap::on(g_truck);
            return to(Step::trailer);
        }
        if (t > 8000) fail("the truck was not made");
        return;
    case Step::trailer: {
        const Point p = road::go(g_job.plan.start.at, h, -road::kHook - stands::kTrailerY[g_job.hitch->trailer].high);
        if (make(g_trailer, trailerModel(g_job.hitch->trailer), {p.x, p.y, p.z + stands::kWheels + .2f}, h)) return to(Step::hook);
        if (t > 8000) fail("the trailer was not made");
        return;
    }
    case Step::hook: {  // the hook comes a moment after the part is on
        Point hook, eye;
        if (t > 800 && !towing(g_truck) && bone(g_truck, joaat("attach_female"), hook) && bone(g_trailer, joaat("attach_male"), eye)) {
            const Point p = at(g_trailer);
            put(g_trailer, {p.x + hook.x - eye.x, p.y + hook.y - eye.y, p.z + hook.z - eye.z + .02f}, crew::heading(g_truck));
            host::native(0x7423906E9A963923ull, {g_truck.a, g_truck.b, g_trailer.a, g_trailer.b, bits(0.f)});  // ATTACH_VEHICLE_TO_TRAILER; the last: the angle between them
        }
        if (towing(g_truck) && !g_asked) g_asked = true, g_since = now - 5000;  // it settles for half a second
        if (g_asked && t > 5500) return to(Step::boat);
        if (!g_asked && t > 5000) fail("the trailer is not on the hook");
        return;
    }
    case Step::boat: {
        if (!g_boat) {
            if (!g_asked) {
                if (made::busy()) return;
                const Point p = at(g_trailer), q = road::go(p, crew::heading(g_trailer), g_job.hitch->ahead);
                g_asked = made::start(g_job.look, {q.x, q.y, p.z + g_job.hitch->up + .12f}, crew::heading(g_trailer));
                if (!g_asked && t > 3000) fail("the boat could not be made");
                return;
            }
            Handle v;
            const int r = made::poll(v);
            if (r < 0) return fail("the boat was not made");
            if (!r) return;
            g_boat = v, g_since = now;
            if (!hooks::isOwn(v.a, v.b)) hooks::own(v.a, v.b, g_job.look);
            host::native(0x1BB2A2C634077DA9ull, {v.a, v.b, 0});  // SET_VEHICLE_CAN_BE_USED_BY_FLEEING_PEDS
            selfTying(g_trailer, true), selfTying(g_boat, true);
            tie();
            return;
        }
        if (!calls::exists(g_boat)) return fail("the boat is gone");
        if (tied(g_boat)) {
            const Point p = at(g_boat), q = at(g_trailer);
            game::logf("%08X is on its trailer after %llu ms, %.2f m from the trailer's middle", g_job.look, t, road::apart(p, q));
            dock::pulseIcon();
            return to(Step::girl);
        }
        if (t > 6000) {
            const Point p = at(g_boat), q = at(g_trailer);
            const float k = crew::heading(g_trailer);
            const Point f = road::ahead(k), r = road::right(k);
            game::logf("not hitched: the boat is %.2f ahead, %.2f right, %.2f up of the trailer, turned %.2f", (p.x - q.x) * f.x + (p.y - q.y) * f.y, (p.x - q.x) * r.x + (p.y - q.y) * r.y, p.z - q.z, road::turned(crew::heading(g_boat) - k));
            return fail("the game did not hitch the boat");
        }
        if (now - g_told > 1000) tie();
        return;
    }
    case Step::girl: {
        if (!g_asked && t < 6000 && wrap::busy()) return;  // nobody sees the truck yet
        const Point p = at(g_truck);
        if (crew::makeGirl(g_girl, {p.x, p.y, p.z + 3}, h, g_asked)) {
            host::native(0x61E3F9C208A4F29Dull, {g_girl.a, g_girl.b, g_truck.a, g_truck.b, static_cast<uint64_t>(-1ll)});  // SET_PED_INTO_VEHICLE, the wheel
            drive(), g_moved = g_onward = now, g_mark = p;
            return to(Step::drive);
        }
        if (t > 14000) fail("she was not made");
        return;
    }
    case Step::drive:
    case Step::wait: {
        const bool driver = calls::exists(g_girl) && !yes(host::native(0x7736AFC7CCE82124ull, {g_girl.a, g_girl.b, 1})) && calls::vehicleOf(g_girl) == g_truck;  // IS_PED_DEAD_OR_DYING
        const bool truck = calls::exists(g_truck) && !yes(host::native(0x18AFB44582A4E077ull, {g_truck.a, g_truck.b})) && yes(host::native(0xF09D8C864792D64Eull, {g_truck.a, g_truck.b, 0, 0})) && towing(g_truck);  // IS_ENTITY_DEAD, IS_VEHICLE_DRIVEABLE
        const Point p = truck ? at(g_truck) : calls::exists(g_trailer) ? at(g_trailer) : me;
        if (truck && calls::speed(g_truck) > .7f) g_moved = now;
        if (road::apart(p, g_mark) > 4) g_onward = now, g_mark = p;
        const bool waiting = g_step == Step::wait;
        const road::Seen seen{waiting ? road::Seen::waiting : road::Seen::driving, driver, truck, calls::exists(g_boat) && calls::exists(g_trailer), road::apart(p, me), t / 1000.f, (now - g_onward) / 1000.f, anySeen(), road::apart(g_for, me)};
        switch (road::next(seen)) {
        case road::Do::takeBack:
            if (anySeen()) break;
            allAway(), dock::out(0), g_result = Result::back;
            return end(seen.boat ? "the player is far away: all of it is taken back" : "the boat is gone");
        case road::Do::giveUpHere:
            game::logf("%s", !seen.driver ? "nobody drives the truck any more" : "the truck does not run any more");
            letGo(), remember();
            crew::toWorld(g_girl, true), crew::toWorld(g_truck, false);
            g_result = Result::brought;
            return end("the boat is left where it stands");
        case road::Do::again:
            return game::logf("stuck at %.1f, %.1f, %.0f m from the player", p.x, p.y, seen.away), again(ped, "it is stuck");
        case road::Do::follow: {
            if (now - g_looked < 3000) break;
            g_looked = now;
            road::Place stop;
            if (!road::stopNear(Roads(me, true), me, p, g_job.rig, stop)) break;  // she keeps to the place she has, and it is looked for again
            g_for = me;
            if (!waiting && road::apart(stop.at, g_job.plan.stop.at) < 15) break;
            g_job.plan.stop = stop, g_moved = g_onward = now, g_mark = p;
            game::logf("the player has gone on: it stops at %.1f, %.1f now, %.0f m from them", stop.at.x, stop.at.y, road::apart(stop.at, me));
            to(Step::drive);
            return drive();
        }
        case road::Do::later:
            if (anySeen()) break;
            game::logf("the player is %.0f m away: the truck comes to where they stop", seen.away);
            allAway();
            return to(Step::later);
        case road::Do::unhook:
            game::logf("the drop begins, %.0f m from the player, after %.1f s", seen.away, seen.since);
            if (road::apart(at(g_girl), me) < kHello) crew::hello(g_girl, ped);
            return to(Step::off);
        case road::Do::stopHere:
            game::logf("the truck gets no further: it waits %.0f m from the player, %.0f m from where it should stop", seen.away, road::apart(p, g_job.plan.stop.at));
            host::native(0x61CD95DFD9F4170Full, {g_truck.a, g_truck.b, bits(4.f), 2, 0, 0});  // BRING_VEHICLE_TO_HALT
            return to(Step::wait);
        case road::Do::goOn: break;
        }
        if (waiting) return;
        const float left = road::apart(p, g_job.plan.stop.at);
        if (left < 4.5f || (left < 25 && now - g_moved > 2000)) {
            game::logf("the truck stops %.0f m from the player after %llu s, %.1f m from where it should, turned %.2f from the road", seen.away, t / 1000, left, road::turned(crew::heading(g_truck) - g_job.plan.stop.heading));
            host::native(0x61CD95DFD9F4170Full, {g_truck.a, g_truck.b, bits(4.f), 2, 0, 0});  // BRING_VEHICLE_TO_HALT
            return to(Step::wait);
        }
        if (seen.still > 8 && now - g_told > 8000) drive();
        return;
    }
    case Step::off:  // she says hello meanwhile, and goes on talking as she leaves (the user, B-070: it took far too long)
        if (!g_asked) {
            if (calls::speed(g_truck) > .3f && t < 4000) return;
            host::native(0x61CD95DFD9F4170Full, {g_truck.a, g_truck.b, bits(2.f), 1, 0, 0});  // BRING_VEHICLE_TO_HALT: stays put meanwhile
            g_asked = true, g_told = now, letGo(), remember();
            dock::giveOwner(ped, g_trailer);
            return;
        }
        if (now - g_told < 700) return;
        if (towing(g_truck)) {
            if (now - g_told > 5000) return fail("the trailer does not come off the hook");
            return letGo();
        }
        host::native(0x62CC82FFB7FEBD6Aull, {g_girl.a, g_girl.b, g_truck.a, g_truck.b, bits(kSpeed), kStyle, 0});  // TASK_VEHICLE_DRIVE_WANDER
        game::logf("the trailer is off the hook, she drives away, %.1f s after the drop began", t / 1000.f);
        g_result = Result::brought;
        return to(Step::gone);
    case Step::gone: {
        if (!calls::exists(g_truck) || !calls::exists(g_girl)) return crew::toWorld(g_girl, true), crew::toWorld(g_truck, false), end("the truck is gone");
        if (!g_asked && (t > 6000 || !crew::talks(g_girl))) g_asked = true, crew::quiet(g_girl, true);
        const float d = road::apart(at(g_truck), me);
        if ((d > 60 && !onScreen(g_truck)) || d > 300) return truckAway(), end("she has driven away");
        if (t > 120000 || !(calls::vehicleOf(g_girl) == g_truck)) return crew::toWorld(g_girl, true), crew::toWorld(g_truck, false), end("the truck is the world's now");
        return;
    }
    default: return;
    }
}

}  // namespace haul
