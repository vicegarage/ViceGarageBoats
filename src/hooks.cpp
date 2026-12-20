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
template <int I> void hkIs(Call* c) {
    const uint64_t model = c->argc > 0 ? c->args[0] : 0;
    o_is[I](c);
    if (!model || !c->ret) return;
    uint64_t none[1] = {};
    const bool yes = c->ret[0] & 0xFF;
    if (!yes && I) return;  // all of them are asked the first question
    if (static_cast<uint32_t>(ask(where::rva(where::kScriptName), none, 0)) != delivery::kScript) return;
    if (!I) delivery::asked(model, yes);
    if (!yes) return;
    bool ours = false;
    for (const auto& m : g_models) ours |= m.load(std::memory_order_relaxed) == model;
    if (ours) c->ret[0] &= ~0xFFull;
}

// ---- bringing a boat ----
// The game makes a "setup" from a vehicle's look and then the vehicle from that, at a place by the nearest road. For the boat that has just
// become the one in use that place moves onto the water by the player. Boats in their berths are made the same way and stay where they are.
Native o_setupOf, o_create;
struct Setup { uint32_t setup, look; };
Setup g_setups[32];  // the game's script thread only
uint32_t g_nextSetup = 0;
void hkSetupOf(Call* c) {
    const uint32_t look = c->argc > 0 ? static_cast<uint32_t>(c->args[0]) : 0;
    o_setupOf(c);
    if (c->ret) g_setups[g_nextSetup++ % 32] = {static_cast<uint32_t>(c->ret[0]), look};
}
// The registered boats the game made, by their handles: those it brings and those in their berths.
struct Made { uint64_t a, b; };
Made g_madeBoats[64];
uint32_t g_nextMade = 0;
void remember(const Call* c) {
    if (!c->ret || !c->ret[0]) return;
    AcquireSRWLockExclusive(&g_lock);
    g_madeBoats[g_nextMade++ % 64] = {c->ret[0], c->ret[1]};
    ReleaseSRWLockExclusive(&g_lock);
}
void hkCreate(Call* c) {
    if (c->argc < 7) return o_create(c);
    uint32_t look = 0;
    for (const Setup& s : g_setups)
        if (s.setup == static_cast<uint32_t>(c->args[0])) look = s.look;
    static owned::List all;
    const owned::Vehicle* v = look && owned::read(g_base, all) ? all.byLook(look) : nullptr;
    if (!v || !v->boat) return o_create(c);
    const struct After { const Call* c; ~After() { remember(c); } } after{c};
    if (!v->inUse()) return o_create(c);
    float at[3], height = 0;
    memcpy(at, &c->args[4], 8), memcpy(at + 2, &c->args[5], 4);
    const Now p = now();
    if (waterAt(at[0], at[1], at[2], height) && std::fabs(at[2] - height) < 3) return o_create(c);  // afloat already
    if (std::hypot(at[0] - p.x, at[1] - p.y) > 400) return o_create(c);                                    // not brought to the player
    const boats::Spot s = waterByPlayer(16);
    if (!s.found) {
        game::logf("no water for the boat near %.0f, %.0f", p.x, p.y);
        return o_create(c);
    }
    waterAt(s.x, s.y, p.z, height);
    uint64_t args[32];
    const int n = c->argc < 32 ? c->argc : 32;
    memcpy(args, c->args, n * sizeof(args[0]));
    args[4] = two(s.x, s.y), args[5] = two(height + 0.5f, 0), args[6] = two(s.heading, 0);
    Call moved{args, c->ret, n, c->retc};
    o_create(&moved);
    game::logf("the boat comes to %.0f, %.0f on the water instead of %.0f, %.0f", s.x, s.y, at[0], at[1]);
}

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
std::atomic<uint32_t> g_who{0};
void hkEnter(uint32_t place, uint32_t kind, uint32_t who, uint32_t area) {
    if (kind == kNear) g_who = who;
    o_enter(place, kind, who, area);
}

}  // namespace

void tell(const Now& n) {
    AcquireSRWLockExclusive(&g_lock);
    g_now = n;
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
uint32_t who() { return g_who; }
void enter(uint32_t place, uint32_t kind, uint32_t who, uint32_t area) { o_enter(place, kind, who, area); }
void leave(uint32_t place, uint32_t kind, uint32_t who, uint32_t area) { o_leave(place, kind, who, area); }

boats::Spot waterByPlayer(float length) {
    const Now p = now();
    struct Around { float z, height; } around{p.z, 0};
    return boats::onWater(p.x, p.y, length,
        [](void* self, float x, float y) { auto* a = static_cast<Around*>(self); return waterAt(x, y, a->z, a->height); },
        [](void* self, float x, float y) { return solidAt(x, y, static_cast<Around*>(self)->height); }, &around);
}

// The game's own search for a space, asked ahead: where the vehicle in use would go.
bool roomFor(bool boat, const Now& p) {
    const float from[4] = {p.x, p.y, p.z, 0};
    uint32_t garage[4] = {};
    alignas(16) uint8_t spot[0x100] = {};
    t_boat = boat;
    const uint32_t found = o_nearest(from, garage, spot, nullptr, 0);
    t_boat = false;
    return found & 0xFF;
}
boats::Refuse refusal(bool boat) {
    static owned::List all;
    const Now p = now();
    boats::Order o;
    o.boat = boat, o.water = !boat || waterByPlayer(16).found;
    if (owned::read(g_base, all))
        if (const owned::Vehicle* v = all.inUse(owned::whoOf(p.inventory))) o.inUse = true, o.boatInUse = v->boat;
    if (o.inUse && o.boatInUse != boat) (o.boatInUse ? o.berth : o.space) = roomFor(o.boatInUse, p);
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
bool othersIn() { return host::linkable(where::rva(where::kBuildList)); }
const char* guard(uint8_t* gameBase) {
    g_base = gameBase;
    return over::hook(where::rva(where::kLoadItems), &hkLoad, &o_load);
}

const char* add(uint8_t* gameBase) {
    g_base = gameBase;
    const auto p = [](auto* f) { return reinterpret_cast<void*>(f); };
    // The one that puts the marinas in comes last: never without the others.
    const struct { uint32_t at; void* to; void* was; } all[] = {
        {where::rva(where::kFreePlaces), p(&hkFree), &o_free}, {where::rva(where::kExitPlaces), p(&hkExit), &o_exit},   {where::rva(where::kFreeSpots), p(&hkSpots), &o_spots},
        {where::rva(where::kNearest), p(&hkNearest), &o_nearest}, {where::rva(where::kIsBoat), p(&hkIs<0>), &o_is[0]},  {where::rva(where::kIsJetski), p(&hkIs<1>), &o_is[1]},
        {where::rva(where::kSetupOf), p(&hkSetupOf), &o_setupOf}, {where::rva(where::kCreate), p(&hkCreate), &o_create}, {where::rva(where::kEnter), p(&hkEnter), &o_enter},       {where::rva(where::kBuildList), p(&hkBuild), &o_build}};
    for (int i = 0; i < 300; i++) {  // after a reload the older copy's hooks may still be there for a moment
        bool clean = true;
        for (const auto& h : all) clean &= over::free(h.at);
        if (clean) break;
        Sleep(10);
    }
    static char why[120];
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
