#include "hooks.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstring>

#include "boats.h"
#include "delivery.h"
#include "game.h"
#include "marinas.h"
#include "over.h"
#include "owned.h"
#include "rows.h"
#include "tables.h"
#include "where.h"

namespace hooks {
namespace {

using rows::copy;

uint8_t* g_base;
SRWLOCK g_lock = SRWLOCK_INIT;
Now g_now;
boats::Eye g_eye;
std::atomic<int> g_loads{0};

Now now() {
    AcquireSRWLockShared(&g_lock);
    const Now n = g_now;
    ReleaseSRWLockShared(&g_lock);
    return n;
}

// ---- natives, called and changed ----
struct Call { uint64_t* args; uint64_t* ret; int32_t argc, retc; };
using Native = void (*)(Call*);
uint64_t ask(uint32_t rva, uint64_t* args, int argc) {  // on the game's script threads
    alignas(16) uint64_t r[4] = {};
    Call c{args, r, argc, 1};
    reinterpret_cast<Native>(g_base + rva)(&c);
    return r[0];
}
uint64_t two(float a, float b) {
    uint64_t v;
    const float f[2] = {a, b};
    memcpy(&v, f, 8);
    return v;
}
bool waterAt(float x, float y, float z, float& height);

// ---- the places, in the game's table while it reads it ----
using Fn = void* (*)(void*, void*, void*, void*);
Fn o_build, o_free, o_exit;
void* hkBuild(void* a, void* b, void* c, void* d) {
    tables::addPlaces();
    void* r = o_build(a, b, c, d);
    tables::addPlaces();  // another mod behind ours has just put its places in: the table with both is ours too
    g_loads++;
    return r;
}
void* hkFree(void* a, void* b, void* c, void* d) { tables::takePlacesOut(); g_loads++; return o_free(a, b, c, d); }
void* hkExit(void* a, void* b, void* c, void* d) { tables::takePlacesOut(); return o_exit(a, b, c, d); }

// ---- looking for a space ----
// The game goes over all places and takes the nearest free point, whatever the vehicle. So it gets to see marinas only for a boat, and
// for a boat nothing else. Everything that counts free spaces is about cars.
using FreeSpots = void (*)(uint32_t id, uint32_t a, uint32_t b, void* each);
using Nearest = uint32_t (*)(const float* from, uint32_t* garage, void* spot, const uint32_t* leftOut, uint32_t n);
FreeSpots o_spots;
Nearest o_nearest;
thread_local bool t_boat = false;  // the search going on is for a boat
void hkSpots(uint32_t id, uint32_t a, uint32_t b, void* each) {
    if (boats::mayStand(t_boat, marinas::byItem(id) >= 0)) o_spots(id, a, b, each);
}
uint32_t hkNearest(const float* from, uint32_t* garage, void* spot, const uint32_t* leftOut, uint32_t n) {
    static owned::List all;  // one thread asks: the game's scripts'
    const owned::Vehicle* inUse = owned::read(g_base, all) ? all.inUse(owned::whoOf(now().inventory)) : nullptr;
    const bool boat = inUse && inUse->boat;
    // For a boat nothing is left out: ViceGarage would take a lot left out as the one to change places with, which no boat may.
    t_boat = boat;
    const uint32_t found = boat ? o_nearest(from, garage, spot, leftOut, 0) : o_nearest(from, garage, spot, leftOut, n);
    t_boat = false;
    static std::atomic<int> said{-1};
    const int what = (boat ? 2 : 0) + ((found & 0xFF) != 0);
    if (said.exchange(what) != what) game::logf("the %s in use %s", boat ? "boat" : "car", found & 0xFF ? "has a free space to go to" : "has no free space to go to");
    return found;
}

// ---- the delivery app's list ----
// Its script asks of every registered vehicle whether it is a boat, a jet ski, a plane or a helicopter, and leaves those out. For the
// player's own boats it hears no. No other script does.
constexpr int kModels = 40;
std::atomic<uint64_t> g_models[kModels];
Native o_is[2];
}  // namespace
bool ownBoat(uint64_t model) {
    bool ours = false;
    for (const auto& m : g_models) ours |= m.load(std::memory_order_relaxed) == model;
    return ours;
}
namespace {
template <int I> void hkIs(Call* c) {
    const uint64_t model = c->argc > 0 ? c->args[0] : 0;
    o_is[I](c);
    if (!model || !c->ret || !(c->ret[0] & 0xFF) || !ownBoat(model)) return;
    uint64_t none[1] = {};
    if (static_cast<uint32_t>(ask(where::rva(where::kScriptName), none, 0)) == delivery::kScript) c->ret[0] &= ~0xFFull;
}

// ---- bringing a boat ----
// When the game has made a registered vehicle it gives it the saved look: so the mod learns which vehicles are the player's boats. The
// delivery app's script holds the one it brings deep below the player, looks for a place by the road, and puts it there and on the ground.
// For a boat that is the water instead.
Native o_equip;
struct Made { uint64_t a, b; };
Made g_madeBoats[64];
uint32_t g_nextMade = 0;
void hkEquip(Call* c) {  // entity, look, ...
    o_equip(c);
    static owned::List all;
    const uint32_t look = c->argc > 2 ? static_cast<uint32_t>(c->args[2]) : 0;
    const owned::Vehicle* v = look && owned::read(g_base, all) ? all.byLook(look) : nullptr;
    if (!v || !v->boat || isOwn(c->args[0], c->args[1])) return;
    AcquireSRWLockExclusive(&g_lock);
    g_madeBoats[g_nextMade++ % 64] = {c->args[0], c->args[1]};
    ReleaseSRWLockExclusive(&g_lock);
    game::logf("one of your boats is there (%08X)", look);
}

Native o_placeAt, o_onGround, o_putDown;
Made g_afloat;  // the boat that was brought last. The game's script thread only, as the next one
boats::Spot g_spot;
bool byApp() {
    uint64_t none[1] = {};
    return static_cast<uint32_t>(ask(where::rva(where::kScriptName), none, 0)) == delivery::kScript;
}
void hkPlaceAt(Call* c) {  // entity, x y z, heading, ...
    if (c->argc < 5 || !isOwn(c->args[0], c->args[1]) || !byApp()) return o_placeAt(c);
    float at[2], z, height = 0;
    memcpy(at, &c->args[2], 8), memcpy(&z, &c->args[3], 4);
    const Now p = now();
    if (const boats::Spot s = waterByPlayer(16); s.found) g_spot = s;
    const boats::Spot s = g_spot;
    const bool wet = s.found && std::hypot(s.x - p.x, s.y - p.y) < 400 && waterAt(s.x, s.y, p.z, height);
    if (z < (wet ? height : p.z) - 5) return o_placeAt(c);  // where it is held
    if (!wet) return game::logf("no water for the boat near %.0f, %.0f: it stays where it is", p.x, p.y);
    uint64_t args[32];
    const int n = c->argc < 32 ? c->argc : 32;
    memcpy(args, c->args, n * sizeof(args[0]));
    args[2] = two(s.x, s.y), args[3] = two(height + 0.5f, 0), args[4] = two(s.heading, 0);
    Call moved{args, c->ret, n, c->retc};
    o_placeAt(&moved);
    g_afloat = {c->args[0], c->args[1]};
    game::logf("the boat comes to %.0f, %.0f on the water instead of %.0f, %.0f", s.x, s.y, at[0], at[1]);
}
bool floats(Call* c) {  // the ground would be the sea's: it hears that this is done
    if (c->argc < 2 || !g_afloat.a || c->args[0] != g_afloat.a || c->args[1] != g_afloat.b || !byApp()) return false;
    if (c->ret) c->ret[0] = 1;
    return true;
}
void hkOnGround(Call* c) { if (!floats(c)) o_onGround(c); }
void hkPutDown(Call* c) { if (!floats(c)) o_putDown(c); }

// GET_WATER_HEIGHT_NO_WAVES. Yes also for land that the sea would be under.
bool waterAt(float x, float y, float z, float& height) {
    alignas(16) float out[4] = {};
    uint64_t args[3] = {two(x, y), two(z, 0), reinterpret_cast<uint64_t>(out)};
    if (!(ask(where::rva(where::kWaterHeight), args, 3) & 0xFF)) return false;
    height = out[0];
    return true;
}

// Whether something solid is there between 6 m above the water and 1.5 m below: land, a jetty, another boat.
bool solidAt(float x, float y, float height) {
    alignas(16) uint32_t got[4] = {}, on[4] = {};
    alignas(16) float pos[4] = {}, normal[4] = {};
    uint64_t ray[8] = {two(x, y), two(height + 6, 0), two(x, y), two(height - 1.5f, 0), 511, 0, 0, 4};  // START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE
    uint64_t seen[6] = {ask(where::rva(where::kRay), ray, 8), reinterpret_cast<uint64_t>(got), reinterpret_cast<uint64_t>(pos), reinterpret_cast<uint64_t>(normal), reinterpret_cast<uint64_t>(on), 0};
    ask(where::rva(where::kRaySeen), seen, 6);  // GET_SHAPE_TEST_RESULT
    return got[0] & 0xFF;
}

// ---- the player at a place ----
using Moved = void (*)(uint32_t place, uint32_t kind, uint32_t who, uint32_t area);
Moved o_enter, o_leave;

}  // namespace

void tell(const Now& n) {
    AcquireSRWLockExclusive(&g_lock);
    g_now = n;
    ReleaseSRWLockExclusive(&g_lock);
}
void eye(const boats::Eye& e) {
    AcquireSRWLockExclusive(&g_lock);
    g_eye = e;
    ReleaseSRWLockExclusive(&g_lock);
}
void ownBoats(const uint64_t* models, int count) {
    for (int i = 0; i < kModels; i++) g_models[i] = i < count ? models[i] : 0;
}
bool isOwn(uint64_t a, uint64_t b) {
    AcquireSRWLockShared(&g_lock);
    bool found = false;
    for (const Made& m : g_madeBoats) found |= m.a == a && m.b == b;
    ReleaseSRWLockShared(&g_lock);
    return found && (a || b);
}
int loads() { return g_loads; }
void enter(uint32_t place, uint32_t kind, uint32_t who, uint32_t area) { o_enter(place, kind, who, area); }
void leave(uint32_t place, uint32_t kind, uint32_t who, uint32_t area) { o_leave(place, kind, who, area); }

boats::Spot waterByPlayer(float length) {
    const Now p = now();
    struct Around { float z, height, radius; boats::Eye eye; } around{p.z, 0, length / 2 + 4, {}};
    AcquireSRWLockShared(&g_lock);
    around.eye = g_eye;
    ReleaseSRWLockShared(&g_lock);
    return boats::onWater(p.x, p.y, length,
        [](void* self, float x, float y) { auto* a = static_cast<Around*>(self); return waterAt(x, y, a->z, a->height); },
        [](void* self, float x, float y) { return solidAt(x, y, static_cast<Around*>(self)->height); },
        [](void* self, float x, float y) { const auto* a = static_cast<Around*>(self); return boats::inView(a->eye, x, y, a->radius); }, &around);
}

// The game's own search for a space, asked ahead: whether the car in use would find one.
bool roomForCar(const Now& p) {
    const float from[4] = {p.x, p.y, p.z, 0};
    uint32_t garage[4] = {};
    alignas(16) uint8_t spot[0x100] = {};
    return o_nearest(from, garage, spot, nullptr, 0) & 0xFF;
}
boats::Refuse refusal(bool boat) {
    static owned::List all;
    const Now p = now();
    boats::Order o;
    o.boat = boat, o.water = !boat;
    if (boat) {
        const boats::Spot s = waterByPlayer(16);
        o.water = s.found, o.inSight = s.inSight;
        if (s.found) g_spot = s;  // for when the player looks at all the water by the time it comes
    }
    if (owned::read(g_base, all))
        if (const owned::Vehicle* v = all.inUse(owned::whoOf(p.inventory))) o.inUse = true, o.boatInUse = v->boat;
    o.berth = p.berth, o.space = o.inUse && !o.boatInUse && boat && roomForCar(p);
    return boats::refuse(o);
}

// The game makes the player's things from a save here, and drops what its tables don't have. So this is where the marinas have to be in, whatever
// else the PC is busy with.
using Load = void* (*)(void*, void*, void*, void*);
Load o_load;
void* hkLoad(void* a, void* b, void* c, void* d) {
    tables::makeSure();
    return o_load(a, b, c, d);
}
bool viceGarageIn() { return host::hookedBy(where::rva(where::kBuildList), L"ViceGarage."); }
bool othersIn() { return host::linkable(where::rva(where::kBuildList)); }
const char* guard(uint8_t* gameBase) {
    g_base = gameBase;
    return over::hook(where::rva(where::kLoadItems), &hkLoad, &o_load);
}

const char* bring() {
    if (const char* no = over::hook(where::rva(where::kOnGround), &hkOnGround, &o_onGround)) return no;
    if (const char* no = over::hook(where::rva(where::kPutDown), &hkPutDown, &o_putDown)) return no;
    return over::hook(where::rva(where::kPlaceAt), &hkPlaceAt, &o_placeAt);
}
const char* add(uint8_t* gameBase) {
    g_base = gameBase;
    const auto p = [](auto* f) { return reinterpret_cast<void*>(f); };
    // The one that puts the marinas in comes last: never without the others.
    const struct { uint32_t at; void* to; void* was; } all[] = {
        {where::rva(where::kFreePlaces), p(&hkFree), &o_free}, {where::rva(where::kExitPlaces), p(&hkExit), &o_exit},   {where::rva(where::kFreeSpots), p(&hkSpots), &o_spots},
        {where::rva(where::kNearest), p(&hkNearest), &o_nearest}, {where::rva(where::kIsBoat), p(&hkIs<0>), &o_is[0]},  {where::rva(where::kIsJetski), p(&hkIs<1>), &o_is[1]},
        {where::rva(where::kEquip), p(&hkEquip), &o_equip},       {where::rva(where::kBuildList), p(&hkBuild), &o_build}};
    for (int i = 0; i < 300; i++) {  // after a reload the older copy's hooks may still be there for a moment
        bool clean = true;
        for (const auto& h : all) clean &= over::free(h.at);
        if (clean) break;
        Sleep(10);
    }
    static char why[120];
    o_enter = reinterpret_cast<Moved>(g_base + where::rva(where::kEnter));
    o_leave = reinterpret_cast<Moved>(g_base + where::rva(where::kLeave));
    for (const auto& h : all)
        if (const char* no = over::free(h.at) ? host::hook(h.at, h.to, static_cast<void**>(h.was)) : "another mod has it") {
            snprintf(why, sizeof(why), "0x%X: %s", h.at, no);
            host::unhook();
            return why;
        }
    return nullptr;
}

}  // namespace hooks
