#include "shop.h"

#include <windows.h>

#include <cmath>
#include <cstdio>

#include "boats.h"
#include "dock.h"
#include "game_calls.h"
#include "game.h"
#include "gifts.h"
#include "listing.h"
#include "owned.h"
#include "sale.h"
#include "script_file.h"
#include "settings.h"
#include "shop_wire.h"
#include "shops.h"
#include "vise.h"

namespace shop {
namespace {

using calls::bits;
using calls::Handle;

constexpr char kState[] = "vicegarage.boatshop.state", kAsk[] = "vicegarage.boatshop.ask", kDo[] = "vicegarage.boatshop.do";
constexpr char kOpen[] = "ViceGarageBoats-shop";  // set while a boat is held: a copy of the mod that is loaded then lets it go
constexpr float kDegree = .0174532925f;

// ---- the script ----
vise_handle_t g_sub{};
SRWLOCK g_lock = SRWLOCK_INIT;
wire::Do g_todo[8];
int g_todos = 0;
bool g_here = false;
ScriptFile g_file;

void VISE_CALL heard(void*, vise_str_view_t, vise_str_view_t payload) {
    char in[256];
    if (payload.len >= sizeof(in)) return;
    memcpy(in, payload.data, payload.len), in[payload.len] = 0;
    const wire::Do d = wire::readDo(in);
    AcquireSRWLockExclusive(&g_lock);
    if (d.what == wire::What::here) g_here = true;
    else if (d.what != wire::What::none && g_todos < 8) g_todo[g_todos++] = d;
    ReleaseSRWLockExclusive(&g_lock);
}
wire::Do next() {
    wire::Do d;
    AcquireSRWLockExclusive(&g_lock);
    if (g_todos) {
        d = g_todo[0];
        for (int i = 1; i < g_todos; i++) g_todo[i - 1] = g_todo[i];
        g_todos--;
    }
    ReleaseSRWLockExclusive(&g_lock);
    return d;
}
void forget() {
    AcquireSRWLockExclusive(&g_lock);
    g_todos = 0;
    ReleaseSRWLockExclusive(&g_lock);
}

// ---- the boat in the shop ----
float asFloat(uint64_t v) {
    const uint32_t u = static_cast<uint32_t>(v);
    float f;
    memcpy(&f, &u, 4);
    return f;
}
float body(const Handle& v) { return asFloat(host::native(0x81CC3E91BDEEC47Aull, {v.a, v.b})); }    // GET_VEHICLE_BODY_HEALTH
float engine(const Handle& v) { return asFloat(host::native(0xBC4DDF7E6F240053ull, {v.a, v.b})); }  // GET_VEHICLE_ENGINE_HEALTH
float lengthOf(const Handle& v) {
    alignas(16) float low[4] = {}, high[4] = {};
    const uint64_t model = host::native(0x6DEF2C9A2589560Cull, {v.a, v.b});
    if (!model) return 9;
    host::native(0x2FAB58182347222Aull, {model, reinterpret_cast<uint64_t>(low), reinterpret_cast<uint64_t>(high)});  // GET_MODEL_DIMENSIONS; it is loaded
    const float l = high[1] - low[1];
    return l > 1 && l < 60 ? l : 9;
}
// The game's text of that number. A boat's name has its item's.
void nameOf(uint32_t item, char* to, size_t cap, const char* none = "Boat") {
    alignas(16) char t[256] = {};
    host::native(0x5649534554584C47ull, {item, reinterpret_cast<uint64_t>(t), sizeof(t)});  // VISE::_GET_TEXT_LABEL
    t[sizeof(t) - 1] = 0;
    snprintf(to, cap, "%s", t[0] ? t : none);
}

struct Open {
    int shop = -1, handle = 0;
    Handle boat;
    float length = 9;
    Handle trailer;      // in the garage: the trailer the boat stands on
    float waterZ = 0;    // and where it is put back in the water
    bool marked = false; // and the garage's mark that it is the player's, taken off meanwhile
    uint64_t mark = 0;
};
Open g_open;
shops::Gate g_gate;
wire::State g_state;
owned::List g_all;
char g_json[65536];

void noCamera() {
    host::native(0x1B6BD1B0CCD7EE98ull, {0, 0, 0, 1, 0, 0});  // RENDER_SCRIPT_CAMS
    if (g_open.handle) host::native(0x2802AEBAB1981F49ull, {static_cast<uint64_t>(g_open.handle), 0});  // DESTROY_CAM
    g_open.handle = 0;
}
void camera() {
    const shops::Shop& s = shops::kAll[g_open.shop];
    const float a = (s.heading + s.cam) * kDegree, d = g_open.length * .95f + 4;
    const float ux = -std::sin(a), uy = std::cos(a), z = 1.4f + g_open.length * .16f;
    const float x = s.x + ux * d, y = s.y + uy * d;
    // It looks past the boat on the left, so that the boat is to the right of the menu. Seen from the camera, left is (uy, -ux).
    const float aside = g_open.length * .22f, tx = s.x + uy * aside, ty = s.y - ux * aside;
    const float dx = tx - x, dy = ty - y, pitch = std::atan2(.6f - z, std::hypot(dx, dy)), yaw = std::atan2(-dx, dy);
    const int was = g_open.handle;
    g_open.handle = static_cast<int>(host::native(0xD81D29F467466460ull, {0x019286A9, calls::two(x, y), bits(z), bits(pitch), bits(yaw), bits(50.f), 1, 2}));  // CREATE_CAMERA_WITH_PARAMS
    host::native(0x9EC7FF3778D6A435ull, {static_cast<uint64_t>(g_open.handle), 1});  // SET_CAM_ACTIVE
    host::native(0x1B6BD1B0CCD7EE98ull, {1, 0, 0, 1, 0, 0});
    if (was) host::native(0x2802AEBAB1981F49ull, {static_cast<uint64_t>(was), 0});
}
void hold(const Handle& v, bool on) { host::native(0x294E68AB82610485ull, {v.a, v.b, on}); }  // FREEZE_ENTITY_POSITION
void place(const Handle& v, float x, float y, float z, float headingDeg) {
    host::native(0xA3DF0FC3F6E71CA9ull, {v.a, v.b, calls::two(x, y), bits(z), bits(headingDeg * kDegree), 0, 0, 0});  // _SET_ENTITY_COORDS_AND_HEADING_NO_OFFSET
}

// ---- the garage ----
// The boat goes up on a trailer that fits it, in the shop's garage, the door open, seen from outside; it goes back into the water when the menu closes.
// What stands in the garage is taken away first (the game puts a boat on a trailer of its own in some).
bool loadModel(uint64_t model) {
    for (int i = 0; i < 300; i++, host::wait(0)) {
        host::native(0x9DB903CF05D701C5ull, {model, 0});  // REQUEST_MODEL
        if (host::native(0x622A2E49ED7C4747ull, {model}) & 0xFF) return true;  // HAS_MODEL_LOADED
    }
    return false;
}
void garageCamera(const shops::Garage& g, float length, float along) {  // chosen for a boat of 6 m; it sees more of a longer one rather than standing back into a wall
    const float h = g.heading * kDegree, mx = -std::sin(h) * along, my = std::cos(h) * along;  // it goes with the trailer
    const float x = g.cx + mx, y = g.cy + my, z = g.cz, fov = std::fmin(58 + std::fmax(length - 6, 0.f) * 2.2f, 85.f);
    const float dx = g.tx + mx - x, dy = g.ty + my - y, pitch = std::atan2(g.tz - z, std::hypot(dx, dy)), yaw = std::atan2(-dx, dy);
    const int was = g_open.handle;
    g_open.handle = static_cast<int>(host::native(0xD81D29F467466460ull, {0x019286A9, calls::two(x, y), bits(z), bits(pitch), bits(yaw), bits(fov), 1, 2}));  // CREATE_CAMERA_WITH_PARAMS
    host::native(0x9EC7FF3778D6A435ull, {static_cast<uint64_t>(g_open.handle), 1});  // SET_CAM_ACTIVE
    host::native(0x1B6BD1B0CCD7EE98ull, {1, 0, 0, 1, 0, 0});  // RENDER_SCRIPT_CAMS
    if (was) host::native(0x2802AEBAB1981F49ull, {static_cast<uint64_t>(was), 0});
}
// The game takes the driver off the seat when the boat is set somewhere else, and one standing on the trailer goes wherever the trailer is taken.
// The player is put back at the wheel when the boat is back in the water.
void atTheWheel(const Handle& boat) {
    const Handle ped = calls::player();
    if (!calls::exists(ped) || !calls::exists(boat)) return;
    host::native(0x61E3F9C208A4F29Dull, {ped.a, ped.b, boat.a, boat.b, 0xFFFFFFFFFFFFFFFFull});  // SET_PED_INTO_VEHICLE: the driver's seat
}
// While the boat is in the garage the player is out of it, unseen and held where the boat lay (the user, 2026-12-21: nobody has to be on the
// boat). With its driver in it the trailer took the boat as its load, and nothing untied them.
// The game puts a boat that is the player's (driven by the player, or with the garage's mark that it is the player's: decor 45EEBD7D) onto a trailer
// under it as its load, and nothing takes it off again (2026-12-21). In the garage the boat has neither; the mark goes back in the water.
constexpr uint32_t kMark = 0x45EEBD7D;
void unmark(const Handle& b) {
    if (!(host::native(0xCB9B2320262E3240ull, {b.a, b.b, kMark}) & 0xFF)) return;  // DECOR_EXIST_ON
    g_open.mark = host::native(0x889D0264BB249D8Dull, {b.a, b.b, kMark}), g_open.marked = true;  // DECOR_GET_INT
    host::native(0x85F775E2D4580A78ull, {b.a, b.b, kMark});  // DECOR_REMOVE
}
void remark(const Handle& b) {
    if (g_open.marked && calls::exists(b)) host::native(0xAD59F6F01770B280ull, {b.a, b.b, kMark, g_open.mark});  // DECOR_SET_INT
    g_open.marked = false;
}
void aside(bool on, float x, float y, float z) {
    const Handle ped = calls::player();
    if (!calls::exists(ped)) return;
    if (on) host::native(0x53E25C7ADC65CCAEull, {ped.a, ped.b, calls::two(x, y), bits(z), 0, 0, 0, 0});  // SET_ENTITY_COORDS_NO_OFFSET: out of the boat
    host::native(0x37B27ED0E86B4B03ull, {ped.a, ped.b, !on});  // SET_ENTITY_VISIBLE
    hold(ped, on);
}
// The trailer takes the boat on it as its load, and nothing unties them (2026-12-21: DETACH_ENTITY, the trailer and carrier calls); only VISE's
// script, which made it, may delete it, and VISE has no call for that. A frozen trailer does not pull the boat (it stayed in the water, also with
// nobody in it), so ours stays frozen in the garage and is used again next time. Another one is deleted or taken far off, but never while the
// player's boat hangs on something: moving the trailer took the boat and the player along.
void dropTrailer(const Handle& t) {
    host::native(0xF7D1A79123E63D77ull, {t.a, t.b, 1, 1});  // SET_ENTITY_AS_MISSION_ENTITY
    alignas(16) uint64_t h[2] = {t.a, t.b};
    host::native(0x73B58F071DF56F62ull, {reinterpret_cast<uint64_t>(h)});  // DELETE_VEHICLE
    host::wait(0);
    if (!calls::exists(t)) return;
    const Handle v = calls::vehicleOf(calls::player());
    if (v && (host::native(0x40A63F48119529C5ull, {v.a, v.b}) & 0xFF)) {  // IS_ENTITY_ATTACHED
        Handle to;
        to.a = host::native(0x75A99B7EA928EC77ull, {v.a, v.b}, &to.b);  // GET_ENTITY_ATTACHED_TO
        if (to == t) return game::logf("the player's boat hangs on this trailer: it stays");
    }
    dock::takeAway(t);
}
// What hangs on a trailer (the game's own boat on its own trailer) is hidden: it cannot be taken off.
Handle loadOf(const Handle& tr, float x, float y) {
    Handle load;
    calls::vehiclesNear(x, y, 8, [&](const Handle& h) {
        if (load || h == tr) return;
        Handle to;
        to.a = host::native(0x75A99B7EA928EC77ull, {h.a, h.b}, &to.b);  // GET_ENTITY_ATTACHED_TO
        if (to == tr) load = h;
    });
    return load;
}
void unseen(const Handle& h) {
    host::native(0x37B27ED0E86B4B03ull, {h.a, h.b, 0});  // SET_ENTITY_VISIBLE
    host::native(0xF6BAC47309907DF6ull, {h.a, h.b, 0, 0});  // SET_ENTITY_COLLISION
    hold(h, true);
}
// Stairs on wheels and stepladders stand in the shops' halls, some in front of the boat (the user, 2026-12-21: remove them). They are part of the
// map, so they are hidden by model around the garage while the boat is in it, and come back when it leaves.
constexpr uint64_t kInTheWay[] = {
    0x9678E38670CA3DCBull,  // prop_am_step_roller_01a
    0x9A89449001867691ull,  // prop_am_step_platform_01a
    0x32C13A53EB4589F3ull,  // prop_am_steps_airport_01a
    0x4E8F043C31FADE51ull,  // prop_am_trailer_stairs_01a
    0x63777BBBDF0B8F35ull,  // prop_am_trailer_stairs_01b
    0x5FEEDF1C7720A0B6ull,  // prop_am_trailer_stairs_01c
    0x56DD465C2AD9E0F3ull,  // prop_am_trailer_stairs_02a
    0x05C596E847A704C4ull, 0x02D713BF2457A91Aull, 0x4A4CEE2D483032F2ull, 0x6DA90734925D9EC8ull, 0x701C51189AB5E1ECull,  // prop_am_stepladder_02a..06a
    0x2091B7ECD5B020B8ull, 0x6DFD3D1762D308BBull, 0x0B14EC47E31A5043ull, 0x7B0A4C31E0523DA4ull,                       // and 07a..10a
};
constexpr float kClear = 14;  // m around the garage's point
constexpr float kUnder = 6;  // m: our trailer, between visits, unseen (vehiclesNear looks round height 0, so not deeper)
void inTheWay(const shops::Garage& g, bool hide) {
    for (const uint64_t m : kInTheWay)
        if (hide) host::native(0x04C3BBD9F967B74Cull, {calls::two(g.x, g.y), bits(g.floor + 1), bits(kClear), m, 1});  // CREATE_MODEL_HIDE
        else host::native(0x8909DEC5C0C7567Aull, {calls::two(g.x, g.y), bits(g.floor + 1), bits(kClear), m, 0});      // REMOVE_MODEL_HIDE
}
bool intoGarage(const Handle& boat) {
    const shops::Shop& s = shops::kAll[g_open.shop];
    const shops::Garage& g = s.garage;
    const uint64_t model = host::native(0x6DEF2C9A2589560Cull, {boat.a, boat.b});  // GET_ENTITY_MODEL
    alignas(16) float low[4] = {}, high[4] = {};
    host::native(0x2FAB58182347222Aull, {model, reinterpret_cast<uint64_t>(low), reinterpret_cast<uint64_t>(high)});  // GET_MODEL_DIMENSIONS: it is loaded
    const shops::OnTrailer t = shops::trailerFor(model, high[1] - low[1], low[2], high[2]);
    if (t.trailer < 0) return game::logf("the boat stays in the water: no trailer fits a boat of %.1f x %.1f m", high[1] - low[1], high[2] - low[2]), false;
    const uint64_t tm = shops::kTrailers[t.trailer].model;
    if (!loadModel(tm)) return game::logf("the trailer did not load"), false;
    alignas(16) float tLow[4] = {}, tHigh[4] = {};
    host::native(0x2FAB58182347222Aull, {tm, reinterpret_cast<uint64_t>(tLow), reinterpret_cast<uint64_t>(tHigh)});  // GET_MODEL_DIMENSIONS
    const shops::Stand st = shops::standIn(g, tLow[1], tHigh[1], low[1], high[1]);
    if (!st.fits) return game::logf("the boat stays in the water: with its trailer it is %.1f m long, too long for this garage", std::fmax(tHigh[1], high[1]) - std::fmin(tLow[1], low[1])), false;
    const float nx = -std::sin(g.heading * kDegree), ny = std::cos(g.heading * kDegree);
    const float trX = g.x + nx * st.trailer, trY = g.y + ny * st.trailer, boX = g.x + nx * st.boat, boY = g.y + ny * st.boat;
    const float tz = g.floor + 1.15f;  // a trailer's own point is that high above its wheels
    const auto atSpot = [&](const Handle& h) {
        const calls::Vec p = calls::position(h);
        return std::hypot(p.x - g.x, p.y - g.y) < 9 && (std::fabs(p.z - tz) < 2.5f || std::fabs(p.z - (tz - kUnder)) < 2.5f);  // ours: in the garage, or put under it
    };
    Handle tr;  // ours from before, if it is the one that fits
    calls::vehiclesNear(g.x, g.y, 9, [&](const Handle& h) {
        if (!tr && host::native(0x6DEF2C9A2589560Cull, {h.a, h.b}) == tm && atSpot(h)) tr = h;
    });
    const Handle held = tr ? loadOf(tr, g.x, g.y) : Handle{};
    calls::vehiclesNear(g.x, g.y, 15, [&](const Handle& h) {  // what else stands in the garage: boats and boat trailers, never one the player has registered
        if (h == boat || h == tr || h == held || dock::isMine(h)) return;  // never a registered one. (Not by the garage mark: the game's own boats in the halls have it too)
        const uint64_t m = host::native(0x6DEF2C9A2589560Cull, {h.a, h.b});
        bool trailer = false;
        for (const shops::Trailer& k : shops::kTrailers) trailer |= k.model == m;
        if (trailer) dropTrailer(h);
        else if (dock::isBoat(h)) dock::takeAway(h);
    });
    if (!tr) {
        if (static_cast<int32_t>(host::native(0x5649534543525631ull, {tm, calls::two(trX, trY), bits(tz), bits(g.heading * kDegree)})) != 1)  // VISE::_CREATE_VEHICLE
            return game::logf("no trailer was made"), false;
        for (int i = 0; i < 60 && !tr; i++, host::wait(0))
            calls::vehiclesNear(g.x, g.y, 7, [&](const Handle& h) {
                if (!tr && host::native(0x6DEF2C9A2589560Cull, {h.a, h.b}) == tm && atSpot(h)) tr = h;
            });
        if (!tr) return game::logf("the trailer was not found"), false;
    }
    inTheWay(g, true);
    place(tr, trX, trY, tz, g.heading), hold(tr, true);
    host::native(0x37B27ED0E86B4B03ull, {tr.a, tr.b, 1});  // SET_ENTITY_VISIBLE: it was put away unseen
    host::native(0x9A3497DBF63B5E2Eull, {tm});  // SET_MODEL_AS_NO_LONGER_NEEDED
    g_open.trailer = tr;
    const float bz = tz + t.above;
    if (const Handle l = loadOf(tr, g.x, g.y)) unseen(l);
    aside(true, s.x, s.y, g_open.waterZ + 1), unmark(boat);
    host::native(0x7DDC3C721FC840F9ull, {boat.a, boat.b, tr.a, tr.b, 0});  // SET_ENTITY_NO_COLLISION_ENTITY: the two do not push each other
    place(boat, boX, boY, bz, g.heading);
    garageCamera(g, high[1] - low[1], st.trailer);
    game::logf("the boat stands on trailer %d in the garage, %.2f m above it%s", t.trailer, t.above,
        (host::native(0x40A63F48119529C5ull, {boat.a, boat.b}) & 0xFF) ? ", and it is tied to something" : "");  // IS_ENTITY_ATTACHED
    return true;
}
void seen() { aside(false, 0, 0, 0); }
void outOfGarage() {
    if (!g_open.trailer) return;
    const shops::Shop& s = shops::kAll[g_open.shop];
    const Handle b = g_open.boat;
    if (calls::exists(b)) place(b, s.x, s.y, g_open.waterZ, s.heading);  // still frozen, back in the water
    host::wait(0);
    inTheWay(s.garage, false);
    if (calls::exists(g_open.trailer)) {  // it stays, frozen, under the floor (see dropTrailer): where the game puts a boat of its own into the garage
        const calls::Vec p = calls::position(g_open.trailer);  // later, the two would hit each other (one burnt, 2026-12-21)
        place(g_open.trailer, p.x, p.y, p.z - kUnder, s.garage.heading);
        host::native(0x37B27ED0E86B4B03ull, {g_open.trailer.a, g_open.trailer.b, 0});  // SET_ENTITY_VISIBLE
    }
    g_open.trailer = {};
    seen();
    remark(b);
    if (calls::exists(b)) hold(b, false), atTheWheel(b);
}
void minimap(bool on) { host::native(0xA1EA197B49682366ull, {on}); }                          // _SET_SHOW_MINIMAP_OVERRIDE

template <size_t N> void set(char (&to)[N], const char* s) { snprintf(to, N, "%s", s); }
uint32_t priceOf(const Handle& boat) {
    const boats::Kind* kind = dock::kindOf(boat);
    uint32_t price = 0;
    return kind && listing::price(kind->item, price) ? price : 0;
}

// What the menu shows now, from the game as it is.
void fill(uint8_t* base, const bool (&owned)[marinas::kCount]) {
    wire::State& s = g_state;
    s = {};
    const boats::Kind* kind = dock::kindOf(g_open.boat);
    const uint32_t price = priceOf(g_open.boat);
    owned::Money m;
    if (!owned::money(base, m)) game::logf("the player's money was not found"), m = {};
    wire::dollars(s.bank, sizeof(s.bank), m.dollars);
    set(s.title, shops::kAll[g_open.shop].name);
    if (kind) nameOf(kind->item, s.model, sizeof(s.model));
    const uint64_t model = host::native(0x6DEF2C9A2589560Cull, {g_open.boat.a, g_open.boat.b});
    if (const uint32_t maker = model ? static_cast<uint32_t>(host::native(0xC25D404CF77FA2CDull, {model})) : 0) nameOf(maker, s.make, sizeof(s.make), "");  // _GET_VEHICLE_MAKE_NAME_HASH_FROM_MODEL
    s.services = 4;
    const auto fact = [&s](const char* name, const char* text) { set(s.fact[s.facts].name, name), set(s.fact[s.facts].text, text), s.facts++; };
    char text[32];
    fact("Type", kind && kind->jetski ? "Jet ski" : "Boat");
    snprintf(text, sizeof(text), "%.0f ft", g_open.length * 3.28084f), fact("Length", text);
    if (const float kg = asFloat(host::native(0xA558E927B96DD88Cull, {g_open.boat.a, g_open.boat.b})); kg > 1 && kg < 1e6f)  // _GET_ENTITY_MASS
        wire::dollars(text, sizeof(text), static_cast<uint64_t>(kg * 2.20462f)), strcat_s(text, " lb"), fact("Weight", text);

    wire::Row& fix = s.service[0];
    set(fix.id, "repair"), set(fix.label, "Repair"), set(fix.title, "Repair"), set(fix.desc, "Repairs engine and collision damage."), set(fix.act, "BUY");
    if (const uint32_t cost = shops::repairDollars(body(g_open.boat), engine(g_open.boat), priceOf(g_open.boat))) {
        wire::dollars(fix.price, sizeof(fix.price), cost, "$");
        fix.lacking = fix.off = m.dollars < cost;
    } else fix.off = true, set(fix.icon, "check"), set(fix.status, "Repaired"), set(fix.sign, "check");

    const auto locked = [](wire::Row& r, const char* why) { r.off = true, set(r.icon, "lock"), set(r.sign, "lock"), set(r.status, why); };
    wire::Row& paint = s.service[1];
    set(paint.id, "respray"), set(paint.label, "Respray"), set(paint.title, "Respray"), set(paint.desc, "Change the vehicle color to reduce recognition."), set(paint.act, "SELECT");
    locked(paint, "Not available yet");

    wire::Row& reg = s.service[2];
    set(reg.id, "register"), set(reg.label, "Register"), set(reg.title, "Register"), set(reg.desc, "Swap plates and register this vehicle as yours."), set(reg.act, "BUY");
    bool any = false;
    for (const bool o : owned) any |= o;
    const sizes::Size size = kind ? kind->size() : sizes::Size::none;
    const dock::Room room = dock::room(base, owned, size);
    set(reg.icon, "boat");
    if (dock::isMine(g_open.boat)) reg.off = true, set(reg.icon, "check"), set(reg.sign, "check"), set(reg.status, "Registered");
    else if (!kind || !kind->keeps || !price) locked(reg, "This boat can't be registered");
    else {
        const uint32_t fee = sale::boatFee(price, static_cast<int>(size), settings::now().registering);
        wire::dollars(reg.price, sizeof(reg.price), fee, "$"), reg.lacking = m.dollars < fee;
        char t[40];
        snprintf(t, sizeof(t), "%d/%d Stored boats", room.all - room.free, room.all);
        if (size == sizes::Size::none) locked(reg, "Too big for any marina");
        else if (!any) locked(reg, "You need a marina to register a boat");
        else if (!room.all) locked(reg, size == sizes::Size::big ? "You need a marina with a big spot" : "You need a marina with a medium spot");
        else if (room.free <= 0) locked(reg, t);
        else set(reg.sign, "boat"), set(reg.status, t), reg.off = reg.lacking;
    }

    wire::Row& sell = s.service[3];
    set(sell.id, "sell"), set(sell.label, "Sell"), set(sell.title, "Sell"), set(sell.desc, "Sell a vehicle to make money."), set(sell.act, "SELL");
    locked(sell, "Not available yet");

    if (!owned::read(base, g_all)) return;
    for (int i = 0; i < g_all.count && s.stored < 64; i++) {
        const owned::Vehicle& v = g_all.all[i];
        if (!v.boat || v.empty()) continue;
        wire::Row& r = s.boat[s.stored++];
        snprintf(r.id, sizeof(r.id), "%08X%08X", v.idHi, v.idLo);
        nameOf(v.key, r.label, sizeof(r.label));
        const int g = marinas::byItem(v.garage);
        set(r.icon, "boat"), set(r.sign, "boat"), set(r.status, g >= 0 ? marinas::kAll[g].name : "Not in a marina");
    }
}
void send() {
    if (wire::stateJson(g_state, g_json, sizeof(g_json))) emit(kState, g_json);
    else game::logf("the shop's menu is too big to send");
}

void close() {
    if (g_open.shop < 0) return;
    emit(kState, "{\"v\":1,\"open\":false}");
    outOfGarage(), noCamera(), minimap(true);
    if (calls::exists(g_open.boat)) hold(g_open.boat, false);
    SetEnvironmentVariableA(kOpen, nullptr);
    game::logf("the player leaves %s", shops::kAll[g_open.shop].name);
    g_open = {}, g_gate.shut();
}

void open(uint8_t* base, int at, const Handle& boat, const bool (&owned)[marinas::kCount]) {
    AcquireSRWLockShared(&g_lock);
    const bool here = g_here;
    ReleaseSRWLockShared(&g_lock);
    if (!here) {
        emit(kAsk, "{\"v\":1}");
        return host::subtitle("The boat shop's menu needs VISE's Luau scripts (vise-luau.asi, part of VISE's default install).");
    }
    const shops::Shop& s = shops::kAll[at];
    g_open = {}, g_open.shop = at, g_open.boat = boat, g_open.length = lengthOf(boat);
    SetEnvironmentVariableA(kOpen, "1");
    const float z = calls::position(boat).z;
    g_open.waterZ = z;
    place(boat, s.x, s.y, z, s.heading);
    hold(boat, true);
    if (!intoGarage(boat)) camera();
    char was[32];
    snprintf(was, sizeof(was), "%d %.2f", at, z);
    SetEnvironmentVariableA(kOpen, was);  // a reload while it is in the garage puts it back into the water
    minimap(false), forget();
    fill(base, owned), send();
    game::logf("a boat of %.1f m is in %s", g_open.length, s.name);
}

void choose(uint8_t* base, const wire::Do& d, uint32_t inventory, const bool (&owned)[marinas::kCount]) {
    fill(base, owned);  // what counts is how it is now, not what the menu showed
    const wire::Row* r = nullptr;
    for (int i = 0; d.list == 1 && i < g_state.services; i++)
        if (!strcmp(g_state.service[i].id, d.id)) r = &g_state.service[i];
    if (!r || r->off) return send();
    g_state.busy = true, send();
    if (!strcmp(d.id, "repair")) {
        const uint32_t cost = shops::repairDollars(body(g_open.boat), engine(g_open.boat), priceOf(g_open.boat));
        owned::Money m;
        if (cost && owned::money(base, m) && gifts::spend(inventory, m, cost)) {
            host::native(0x562E51A9867EED7Dull, {g_open.boat.a, g_open.boat.b});  // SET_VEHICLE_FIXED
            game::logf("repaired for $%u", cost);
        } else host::subtitle("The boat could not be repaired.");
    } else if (!strcmp(d.id, "register")) {
        if (!dock::enroll(base, g_open.boat, inventory, owned)) host::subtitle("The boat could not be registered.");
        else if (g_open.trailer) unmark(g_open.boat);  // now it has the mark: off again while it is in the garage
    }
    fill(base, owned), send();
}

}  // namespace

void start() {
    g_file.write(201, 202, L"vicegarageboats_shop");
    const vise_host_api_v1* a = host::api();
    if (!a || !a->subscribe_event || !a->emit_event) return game::logf("the shop's menu: this VISE has no events");
    if (const vise_status_t s = a->subscribe_event(a->ctx, view(kDo), heard, nullptr, &g_sub); s != VISE_OK) return game::logf("the shop's menu: no events: %s", vise_status_name(s));
    emit(kAsk, "{\"v\":1}");  // for a script that was there first
}
void stop() {
    if (g_open.shop >= 0) emit(kState, "{\"v\":1,\"open\":false}");
    const vise_host_api_v1* a = host::api();
    if (a && a->unsubscribe_event && (g_sub.id || g_sub.generation)) a->unsubscribe_event(a->ctx, g_sub), g_sub = {};
    g_file.remove();
}
void saveLoaded() { close(), g_gate.open(); }

void frame(uint8_t* base, const Handle& ped, const bool (&owned)[marinas::kCount]) {
    static bool first = true;
    const Handle v = calls::vehicleOf(ped);
    if (first) {
        first = false;
        char t[32];
        if (GetEnvironmentVariableA(kOpen, t, sizeof(t))) {  // the copy before went while a boat was in the shop
            int at = -1;
            float z = 0;
            if (v && sscanf_s(t, "%d %f", &at, &z) == 2 && at >= 0 && at < shops::kCount) place(v, shops::kAll[at].x, shops::kAll[at].y, z, shops::kAll[at].heading);
            noCamera(), minimap(true), seen(), SetEnvironmentVariableA(kOpen, nullptr), g_gate.shut();
            if (v) hold(v, false);
        }
    }
    if (g_open.shop >= 0) {
        if (!calls::exists(g_open.boat) || (!g_open.trailer && !(v == g_open.boat))) return close();
        const wire::Do d = next();
        if (d.what == wire::What::exit) return close();
        if (d.what == wire::What::row) choose(base, d, calls::inventoryOf(ped), owned);
        return;
    }
    const calls::Vec p = calls::position(v ? v : ped);  // far from every shop, in a boat or not: the next one may open
    bool by = false;
    for (const shops::Shop& s : shops::kAll) by |= std::hypot(s.x - p.x, s.y - p.y) < shops::kGone + 5;
    if (!by) return g_gate.open();
    if (!v || !dock::isBoat(v)) return;
    if (const int at = g_gate.ask(p.x, p.y, calls::speed(v)); at >= 0) open(base, at, v, owned);
}

}  // namespace shop
