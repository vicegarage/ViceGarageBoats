#include "hooks.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstring>

#include "boats.h"
#include "delivery.h"
#include "game.h"
#include "made_ring.h"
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
void* hkFree(void* a, void* b, void* c, void* d) { tables::freePlaces(); g_loads++; return o_free(a, b, c, d); }
void* hkExit(void* a, void* b, void* c, void* d) { tables::freePlaces(); return o_exit(a, b, c, d); }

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

// ---- the player's boats ----
// When the game has made a registered vehicle it gives it the saved look: so the mod learns which vehicles are the player's boats.
Native o_equip;
struct Made { uint64_t a, b; uint32_t look; };
Made g_madeBoats[64];
uint32_t g_nextMade = 0;
void hkEquip(Call* c) {  // entity, look, ...
    o_equip(c);
    static owned::List all;
    const uint32_t look = c->argc > 2 ? static_cast<uint32_t>(c->args[2]) : 0;
    const owned::Vehicle* v = look && owned::read(g_base, all) ? all.byLook(look) : nullptr;
    if (!v || !v->boat || isOwn(c->args[0], c->args[1])) return;
    own(c->args[0], c->args[1], look);
    game::logf("one of your boats is there (%08X)", look);
}

// GET_WATER_HEIGHT_NO_WAVES. Yes also for land that the sea would be under.
bool waterAt(float x, float y, float z, float& height) {
    alignas(16) float out[4] = {};
    uint64_t args[3] = {two(x, y), two(z, 0), reinterpret_cast<uint64_t>(out)};
    if (!(ask(where::rva(where::kWaterHeight), args, 3) & 0xFF)) return false;
    height = out[0];
    return true;
}

// Whether something solid is there between 6 m above the water and 1.5 m below: land, a jetty. (Vehicles are not seen by it.)
static bool hitThere(float x, float y, float top, float bottom) {
    alignas(16) uint32_t got[4] = {}, on[4] = {};
    alignas(16) float pos[4] = {}, normal[4] = {};
    uint64_t ray[8] = {two(x, y), two(top, 0), two(x, y), two(bottom, 0), 511, 0, 0, 4};  // START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE
    uint64_t seen[6] = {ask(where::rva(where::kRay), ray, 8), reinterpret_cast<uint64_t>(got), reinterpret_cast<uint64_t>(pos), reinterpret_cast<uint64_t>(normal), reinterpret_cast<uint64_t>(on), 0};
    ask(where::rva(where::kRaySeen), seen, 6);  // GET_SHAPE_TEST_RESULT
    return got[0] & 0xFF;
}
bool solidAt(float x, float y, float height) { return hitThere(x, y, height + 6, height - 1.5f); }
// A roof over the water (a boathouse's: a delivered boat once began inside one, 2026-12-21). Only for where a boat begins: a way may go under a bridge.
bool roofedAt(float x, float y, float height) { return hitThere(x, y, height + 40, height + 6); }

// ---- the player at a place ----
using Moved = void (*)(uint32_t place, uint32_t kind, uint32_t who, uint32_t area);
Moved o_enter, o_leave;

}  // namespace

bool hitBetween(float x, float y, float top, float bottom) { return hitThere(x, y, top, bottom); }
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
// The list is also kept where the next copy of the mod finds it after a hot reload: without it that copy did not know the boats lying in the
// world as the player's, and made them again.
constexpr const char* kKept = "ViceGarageBoats-made";
void keep() {
    static char t[64 * 44 + 16];
    int n = 0;
    AcquireSRWLockShared(&g_lock);
    n += snprintf(t + n, sizeof(t) - n, "%u", g_nextMade);
    for (const Made& m : g_madeBoats)
        if (m.a || m.b) n += snprintf(t + n, sizeof(t) - n, " %llX:%llX:%X", static_cast<unsigned long long>(m.a), static_cast<unsigned long long>(m.b), m.look);
    ReleaseSRWLockShared(&g_lock);
    SetEnvironmentVariableA(kKept, t);
}
void own(uint64_t a, uint64_t b, uint32_t look) {
    AcquireSRWLockExclusive(&g_lock);
    g_madeBoats[g_nextMade++ % 64] = {a, b, look};
    ReleaseSRWLockExclusive(&g_lock);
    keep();
}
void tidy(bool (*exists)(uint64_t a, uint64_t b)) {  // on the script's thread, the only one that writes the list
    if (g_nextMade < made_ring::kTidyAt) return;
    Made m[64];
    AcquireSRWLockShared(&g_lock);
    memcpy(m, g_madeBoats, sizeof(m));
    uint32_t next = g_nextMade;
    ReleaseSRWLockShared(&g_lock);
    made_ring::tidy(m, next, exists);
    AcquireSRWLockExclusive(&g_lock);
    memcpy(g_madeBoats, m, sizeof(m)), g_nextMade = next;
    ReleaseSRWLockExclusive(&g_lock);
    keep();
}
void recall() {
    static char t[64 * 44 + 16];
    if (!GetEnvironmentVariableA(kKept, t, sizeof(t))) return;
    char* at = t;
    const unsigned long next = strtoul(at, &at, 10);
    AcquireSRWLockExclusive(&g_lock);
    int i = 0;
    for (; i < 64 && *at; i++) {
        unsigned long long a = 0, b = 0;
        unsigned int look = 0;
        if (sscanf_s(at, " %llX:%llX:%X", &a, &b, &look) != 3) break;
        g_madeBoats[i] = {a, b, look};
        at = strchr(at + 1, ' ');
        if (!at) { i++; break; }
    }
    g_nextMade = static_cast<uint32_t>(i < 64 ? i : next);
    ReleaseSRWLockExclusive(&g_lock);
    game::logf("%d boats from before the reload are known again", i);
}
Twin twin(uint64_t inA, uint64_t inB, bool (*exists)(uint64_t a, uint64_t b)) {
    Made m[64];
    AcquireSRWLockShared(&g_lock);
    const uint32_t next = g_nextMade;
    memcpy(m, g_madeBoats, sizeof(m));
    ReleaseSRWLockShared(&g_lock);
    const auto at = [&](int i) -> const Made& { return m[(next + i) % 64]; };  // the oldest first
    for (int i = 0; i < 64; i++)
        for (int j = i + 1; j < 64; j++) {
            const Made &old = at(i), &last = at(j);
            if (!old.a || !old.look || old.look != last.look || (old.a == last.a && old.b == last.b)) continue;
            if (!exists(old.a, old.b) || !exists(last.a, last.b)) continue;
            const Made& go = old.a == inA && old.b == inB ? last : old;
            return {go.a, go.b};
        }
    return {};
}
void disown(uint64_t a, uint64_t b) {
    AcquireSRWLockExclusive(&g_lock);
    for (Made& m : g_madeBoats)
        if (m.a == a && m.b == b) m = {};
    ReleaseSRWLockExclusive(&g_lock);
    keep();
}
Twin withLook(uint32_t look, bool (*exists)(uint64_t a, uint64_t b)) {
    Made m[64];
    AcquireSRWLockShared(&g_lock);
    const uint32_t next = g_nextMade;
    memcpy(m, g_madeBoats, sizeof(m));
    ReleaseSRWLockShared(&g_lock);
    for (uint32_t i = 1; i <= 64; i++)  // the newest first: a boat just delivered, not an old copy of it
        if (const Made& k = m[(next - i) % 64]; look && k.a && k.look == look && exists(k.a, k.b)) return {k.a, k.b};
    return {};
}
bool made(int i, Twin& vehicle, uint32_t& look) {
    if (i < 0 || i >= 64) return false;
    AcquireSRWLockShared(&g_lock);
    const Made m = g_madeBoats[i];
    ReleaseSRWLockShared(&g_lock);
    vehicle = {m.a, m.b}, look = m.look;
    return true;
}
bool isOwn(uint64_t a, uint64_t b) {
    AcquireSRWLockShared(&g_lock);
    bool found = false;
    for (const Made& m : g_madeBoats) found |= m.a == a && m.b == b;
    ReleaseSRWLockShared(&g_lock);
    return found && (a || b);
}
uint32_t lookOf(uint64_t a, uint64_t b) {
    AcquireSRWLockShared(&g_lock);
    uint32_t look = 0;
    for (const Made& m : g_madeBoats)
        if (a && m.a == a && m.b == b) look = m.look;
    ReleaseSRWLockShared(&g_lock);
    return look;
}
int loads() { return g_loads; }
void enter(uint32_t place, uint32_t kind, uint32_t who, uint32_t area) { o_enter(place, kind, who, area); }
void leave(uint32_t place, uint32_t kind, uint32_t who, uint32_t area) { o_leave(place, kind, who, area); }

boats::Way waterByPlayer(float length, const boats::Spot* from, float width, const Hull* others, int count) {
    const Now p = now();
    struct Around { float z, height, radius; boats::Eye eye; const Hull* others; int count; } around{p.z, 0, length / 2 + 4, {}, others, count};
    AcquireSRWLockShared(&g_lock);
    around.eye = g_eye;
    ReleaseSRWLockShared(&g_lock);
    return boats::wayOverWater(p.x, p.y, length,
        [](void* self, float x, float y) { auto* a = static_cast<Around*>(self); return waterAt(x, y, a->z, a->height); },
        [](void* self, float x, float y) {
            const auto* a = static_cast<Around*>(self);
            for (int i = 0; i < a->count; i++) {
                const Hull& o = a->others[i];
                const float dx = x - o.x, dy = y - o.y, s = std::sin(o.heading), c = std::cos(o.heading);
                if (std::fabs(dy * c - dx * s) < o.length / 2 + .5f && std::fabs(dx * c + dy * s) < o.width / 2 + .5f) return true;
            }
            return solidAt(x, y, a->height);
        },
        [](void* self, float x, float y) {  // not a place to begin: in sight, or under a roof
            const auto* a = static_cast<Around*>(self);
            return boats::inView(a->eye, x, y, a->radius) || roofedAt(x, y, a->height);
        }, &around, from, width);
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
        const boats::Spot s = waterByPlayer(16).spot;
        o.water = s.found, o.inSight = s.inSight;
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

const char* add(uint8_t* gameBase) {
    g_base = gameBase;
    const auto p = [](auto* f) { return reinterpret_cast<void*>(f); };
    // The one that puts the marinas in comes last: never without the others.
    const struct { uint32_t at; void* to; void* was; } all[] = {
        {where::rva(where::kFreePlaces), p(&hkFree), &o_free}, {where::rva(where::kExitPlaces), p(&hkExit), &o_exit},   {where::rva(where::kFreeSpots), p(&hkSpots), &o_spots},
        {where::rva(where::kNearest), p(&hkNearest), &o_nearest},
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
