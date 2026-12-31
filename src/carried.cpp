#include "carried.h"

#include <windows.h>

#include <cmath>
#include <cstring>

#include "carried_places.h"
#include "dock.h"
#include "game.h"
#include "hooks.h"
#include "mods.h"
#include "sign_model.h"
#include "signs.h"

namespace carried {
namespace {

using calls::bits;
using calls::Handle;
using calls::two;

constexpr int kThings = kGears * kMost;
constexpr float kNear = 110, kFar = 130;  // m from the player: made, taken away again. Such small things can't be made out from farther
constexpr float kBelow = 8;               // m under the boat: there a thing comes, out of sight, before it is put on
constexpr float kDegree = .0174532925f;

struct Worn {
    Handle boat;
    uint32_t look = 0;
    bool copy = false;                       // for a picture
    bool shop = false;                       // in the shop: with the vest that has no prompt
    const Place* at[kGears] = {};            // what it should have
    Handle thing[kThings];
    int tries[kThings] = {};
    bool said = false;
};
Worn g_worn[24];
struct Asked {  // the one thing that has been asked for and not come yet. One at a time: each is found again by its model and its spot
    uint64_t model = 0;
    calls::Vec at;
    Handle boat;
    const Prop* prop = nullptr;
    int thing = 0;
    ULONGLONG since = 0;
} g_asked;
struct Late { uint64_t model; calls::Vec at; ULONGLONG until; } g_late[8];  // given up on, but it could still come
Handle g_tryBoat;
int g_try[kGears] = {-1};  // the spot
ULONGLONG g_look = 0;
bool g_loaded = false;  // another save: nothing of before counts any more

Handle standing(uint64_t model, const calls::Vec& p) {  // GET_CLOSEST_OBJECT_OF_TYPE
    Handle h;
    h.a = host::native(0xB6C9BC961EBC05DDull, {two(p.x, p.y), bits(p.z), bits(2.f), model, 0, 0}, &h.b);
    return calls::exists(h) ? h : Handle{};
}
void remove(Handle& h) {  // DELETE_OBJECT
    alignas(16) uint64_t at[2] = {h.a, h.b};
    if (calls::exists(h)) host::native(0x78DD3D9C6CE6EBD9ull, {reinterpret_cast<uint64_t>(at)});
    h = {};
}
bool fixed(const Handle& h) { return host::native(0x40A63F48119529C5ull, {h.a, h.b}) & 0xFF; }  // IS_ENTITY_ATTACHED
void fix(const Handle& h, const Handle& boat, const Prop& p) {
    const auto bone = static_cast<int32_t>(host::native(0x3893EDB145357016ull, {boat.a, boat.b, signs::key32("chassis")}));  // GET_ENTITY_BONE_INDEX_BY_NAME
    host::native(0xF6BAC47309907DF6ull, {h.a, h.b, 0, 0});  // SET_ENTITY_COLLISION
    host::native(0x54F86920946442C7ull, {h.a, h.b, boat.a, boat.b, static_cast<uint64_t>(static_cast<int64_t>(bone)), two(p.x, p.y), bits(p.z), two(p.pitch * kDegree, p.roll * kDegree),
                                         bits(p.yaw * kDegree), 0, 0, 0, 0, 2});  // ATTACH_ENTITY_TO_ENTITY: place, turn, four switches, order of the turns
}
uint32_t itemOf(const Handle& boat, Gear g) {  // the list may name the game's other item for the same model
    const boats::Kind* k = dock::kindOf(boat);
    if (!k) return 0;
    const boats::Kind* other = offered(k->item, g) ? nullptr : dock::sameModel(*k);
    return other && offered(other->item, g) ? other->item : k->item;
}
struct Slots {  // what is on the boat, for carried::find
    const mods::On& on;
    template <class F> void operator()(uint32_t slot, const F& f) const {
        for (int i = 0; i < on.n; i++)
            if (on.slot[i] == slot && on.item[i]) f(on.item[i]);
    }
};
const Place* placeOn(const Handle& boat, Gear g, int spot, const mods::On& on) {
    const Place* p = find(kPlaces, kPlaceCount, itemOf(boat, g), g, spot, Slots{on});
    return p && p->count ? p : nullptr;
}
int withRoom(const Handle& boat, Gear g, int spot, const mods::On& on) {
    if (placeOn(boat, g, spot, on)) return spot;
    for (int s = 0; s < kSpots; s++)
        if (placeOn(boat, g, s, on)) return s;
    return spot;
}
void takeOff(Worn& w, int gear) {
    for (int i = gear * kMost; i < (gear + 1) * kMost; i++) remove(w.thing[i]), w.tries[i] = 0;
    w.at[gear] = nullptr, w.said = false;
}
void giveUp(bool late) {  // on the one asked for
    if (late)
        for (Late& l : g_late)
            if (!l.model) { l = {g_asked.model, g_asked.at, GetTickCount64() + 60000}; break; }
    g_asked = {};
}
Worn* of(const Handle& boat) {
    for (Worn& w : g_worn)
        if (w.boat == boat) return &w;
    return nullptr;
}
void wants(const Handle& boat, uint32_t look, const calls::Vec& me) {  // one boat of the player's
    Worn* w = of(boat);
    const bool tried = g_tryBoat == boat;
    int gear[kGears];
    bool any = false;
    const upgrades::Boat b = upgrades::of(look);
    for (int g = 0; g < kGears; g++) gear[g] = tried ? g_try[g] : look ? spotOf(b, static_cast<Gear>(g)) : -1, any |= gear[g] >= 0;
    if (any && !(w && w->copy)) {
        const calls::Vec p = calls::position(boat);
        any = std::hypot(p.x - me.x, p.y - me.y) < (w ? kFar : kNear);
    }
    if (!any) {
        if (w) for (int g = 0; g < kGears; g++) takeOff(*w, g);
        if (w && !w->copy) *w = {};
        return;
    }
    mods::On on;
    if (!mods::on(boat, on)) return;  // the next time round
    if (!w && !(w = of({}))) return;
    w->boat = boat, w->look = look;
    if (w->shop != tried) takeOff(*w, kScuba), w->shop = tried;  // the other vest
    for (int g = 0; g < kGears; g++) {
        const Place* p = gear[g] >= 0 ? placeOn(boat, static_cast<Gear>(g), withRoom(boat, static_cast<Gear>(g), gear[g], on), on) : nullptr;
        if (p == w->at[g]) continue;
        takeOff(*w, g), w->at[g] = p;
    }
}
int missing(const Worn& w) {  // the next to be made; -1: none
    for (int g = 0; g < kGears; g++)
        for (int i = 0; w.at[g] && i < w.at[g]->count; i++)
            if (const int t = g * kMost + i; !w.thing[t] && w.tries[t] < 3) return t;
    return -1;
}

}  // namespace

bool offered(uint32_t boat, Gear g) {
    for (const Place& p : kPlaces)
        if (p.boat == boat && p.gear == g && p.count) return true;
    return false;
}
const char* spotName(const Handle& boat, Gear g, int spot) {
    const uint32_t item = itemOf(boat, g);
    for (const Place& p : kPlaces)
        if (p.boat == item && p.gear == g && p.spot == spot && p.name) return p.name;
    return nullptr;
}
int roomFor(Gear g, int spot) {
    mods::On on;
    return g_tryBoat && mods::on(g_tryBoat, on) ? withRoom(g_tryBoat, g, spot, on) : spot;
}
const char* whyNot(Gear g, int spot) {
    mods::On on;
    if (!g_tryBoat || !mods::on(g_tryBoat, on)) return nullptr;
    const Place* p = find(kPlaces, kPlaceCount, itemOf(g_tryBoat, g), g, spot, Slots{on});
    return p && p->count ? nullptr : EN("No room with what is on the boat now");
}
const sight::Focus* focus(Gear g, int spot) {
    static sight::Focus f[kGears][kSpots];  // one each: the camera tells them apart by where they are kept
    mods::On on;
    if (!g_tryBoat || !mods::on(g_tryBoat, on)) return nullptr;
    const Place* p = find(kPlaces, kPlaceCount, itemOf(g_tryBoat, g), g, spot, Slots{on});
    return p && p->count ? &(f[g][spot] = focusOf(*p)) : nullptr;
}
void tryOn(const Handle& boat, int scuba) {
    if (!(g_tryBoat == boat) || g_try[kScuba] != scuba) g_look = 0;  // at once
    g_tryBoat = boat, g_try[kScuba] = scuba;
}
void copy(const Handle& boat, uint32_t look) {
    Worn* w = of(boat);
    if (!w && !(w = of({}))) return;
    if (!w->copy) g_look = 0;
    w->boat = boat, w->look = look, w->copy = true;
}
bool whole(const Handle& boat) {
    if (!g_look) return false;
    const Worn* w = of(boat);
    return !w || (missing(*w) < 0 && !(g_asked.prop && g_asked.boat == boat));
}
void saveLoaded() { g_loaded = true; }
void frame(const Handle& ped) {
    if (g_loaded) stop();
    const ULONGLONG now = GetTickCount64();
    for (Worn& w : g_worn)
        if (w.boat && !calls::exists(w.boat)) {  // gone, and what was on it with it
            for (Handle& h : w.thing) remove(h);
            w = {};
        }
    if (now >= g_look) {
        g_look = now + 500;
        const calls::Vec me = calls::position(ped);
        hooks::Twin t;
        uint32_t look = 0;
        bool shop = false;
        for (int i = 0; i < 64 && hooks::made(i, t, look); i++)
            if (const Handle h{t.a, t.b}; calls::exists(h)) wants(h, look, me), shop |= h == g_tryBoat;
        if (!shop && calls::exists(g_tryBoat)) wants(g_tryBoat, 0, me);
        for (Worn& w : g_worn) {
            if (w.copy) wants(w.boat, w.look, me);
            else if (w.boat && !(w.boat == g_tryBoat) && !hooks::lookOf(w.boat.a, w.boat.b)) wants(w.boat, 0, me);  // no longer the player's
            for (int i = 0; i < kThings; i++)  // the game took one away: again
                if (w.thing[i] && (!calls::exists(w.thing[i]) || !fixed(w.thing[i]))) remove(w.thing[i]);
        }
        for (Late& l : g_late)
            if (l.model) {
                if (Handle h = standing(l.model, l.at)) remove(h), l = {};
                else if (now > l.until) l = {};
            }
    }
    if (g_asked.prop) {
        if (Handle h = standing(g_asked.model, g_asked.at)) {
            Worn* w = of(g_asked.boat);
            const Place* p = w ? w->at[g_asked.thing / kMost] : nullptr;
            if (p && &p->props[g_asked.thing % kMost] == g_asked.prop && g_asked.model == signs::key64(modelOf(*g_asked.prop, w->shop))) fix(h, w->boat, *g_asked.prop), w->thing[g_asked.thing] = h;
            else remove(h);  // changed meanwhile
            g_asked = {};
        } else if (now - g_asked.since > 5000) game::logf("the boat's gear: \"%s\" does not come", g_asked.prop->model), giveUp(true);
        else return;
    }
    for (Worn& w : g_worn) {
        const int t = w.boat ? missing(w) : -1;
        if (t < 0) {
            int n = 0;
            for (const Handle& h : w.thing) n += !!h;
            if (w.boat && !w.said && n) w.said = true, game::logf("boat %08X carries scuba gear: %d things on", w.look, n);
            continue;
        }
        const Prop& p = w.at[t / kMost]->props[t % kMost];
        w.tries[t]++;
        g_asked = {signs::key64(modelOf(p, w.shop)), calls::position(w.boat), w.boat, &p, t, now};
        g_asked.at.z -= kBelow;
        const int r = static_cast<int32_t>(host::native(0x5649534543524F31ull, {g_asked.model, two(g_asked.at.x, g_asked.at.y), bits(g_asked.at.z), 0}));  // VISE::_CREATE_OBJECT
        if (r != 1) game::logf("the boat's gear: \"%s\" could not be made (%d)", p.model, r), giveUp(true);
        return;
    }
}
void stop() {
    if (g_asked.prop) {
        if (Handle h = standing(g_asked.model, g_asked.at)) remove(h);
    }
    for (Worn& w : g_worn)
        for (Handle& h : w.thing) remove(h);
    for (Worn& w : g_worn) w = {};
    for (Late& l : g_late) l = {};
    g_asked = {}, g_tryBoat = {}, g_look = 0, g_loaded = false;
}

}  // namespace carried
