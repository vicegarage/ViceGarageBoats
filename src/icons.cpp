#include "icons.h"

#include <atomic>
#include <cstdint>
#include <cstring>

#include "game.h"
#include "host.h"
#include "marinas.h"
#include "over.h"
#include "rows.h"
#include "where.h"

namespace icons {
namespace {

// The game's styles for a garage on sale and for the player's own, and the picture both have.
constexpr uint32_t kForSale = 0xE87FC040, kOwned = 0x493FE1FE, kGarage = 0x79B23F08;

struct Made { std::atomic<int32_t> id; sale::Icon icon; };  // the id is read by the game's scripts too
Made g_made[marinas::kCount];

uint64_t two(float x, float y) {
    uint32_t a, b;
    memcpy(&a, &x, 4), memcpy(&b, &y, 4);
    return a | uint64_t(b) << 32;
}
bool exists(int32_t id) { return id && (host::native(0xBF7F4C4E327D05E8ull, {static_cast<uint32_t>(id)}) & 0xFF); }  // DOES_BLIP_EXIST

// What the realty app asks for "Set destination" and "View on map": a place's icon, and its position.
// The game looks these up among its own places only. Never answer its other question, which place an icon is of:
// the code that makes the route then looks that place up in the game's own table without a check, and the game crashes.
int32_t (*o_iconOf)(uint32_t place, int32_t which);
float* (*o_positionOf)(float* out, uint32_t place, uint64_t, uint64_t);

int32_t hkIconOf(uint32_t place, int32_t which) {
    const int marina = marinas::byPlace(place);
    return marina < 0 ? o_iconOf(place, which) : which > 0 ? 0 : g_made[marina].id.load();  // -1: whichever it has
}
float* hkPositionOf(float* out, uint32_t place, uint64_t a, uint64_t b) {
    float* r = o_positionOf(out, place, a, b);
    const int marina = marinas::byPlace(place);
    if (marina < 0) return r;
    const auto& at = marinas::kAll[marina].at;
    out[0] = at.x, out[1] = at.y, out[2] = at.z, out[3] = at.x;  // the game has x there once more
    return r;
}

// "View on map": the map goes to a place only when it finds it among the places of its groups. This is the group with the
// game's garages; ours are put behind them, in a copy of the list.
// The garages the player owns are in a second group as well, and the way up from one of those leads there.
constexpr uint32_t kGarages = 0xD5DA9DC6, kOwnedGarages = 0xC2AEC813;
uint32_t g_sentToOwned = 0;  // of ours, the one whose way was given last, if that led to the second group
struct Entry { uint32_t place, set; uint64_t unused; float x, y, z, x2; };
struct Entries { const Entry* first; uint32_t count, size; };
static_assert(sizeof(Entry) == 0x20 && sizeof(Entries) == 0x10);
Entries* (*o_entries)(Entries* out, uint32_t group, uint8_t* found);
Entries* hkEntries(Entries* out, uint32_t group, uint8_t* found) {  // only the game's scripts ask this
    Entries* r = o_entries(out, group, found);
    constexpr uint32_t kRoom = 64;
    static Entry all[kRoom];
    if ((group != kGarages && group != kOwnedGarages) || !out->first || out->size != sizeof(Entry) || out->count > kRoom - marinas::kCount) return r;
    if (!rows::copy(all, out->first, out->count * sizeof(Entry))) return r;
    uint32_t n = out->count;
    for (int i = 0; i < marinas::kCount; i++) {
        const marinas::Marina& l = marinas::kAll[i];
        if (g_made[i].id && (group == kGarages || g_made[i].icon == sale::Icon::owned || l.place == g_sentToOwned)) all[n++] = {l.place, 1, 0, l.at.x, l.at.y, l.at.z, l.at.x};
    }
    out->first = all, out->count = n;
    return r;
}

// What the map asks about each of those places. The game has no such records for ours, and every garage of its own gives the
// same answers, so for ours it is asked about one of those. All of these only read.
constexpr uint32_t kGameGarage = 0x0F5C8469;
struct Call { uint64_t* args; uint64_t* ret; int32_t argc, retc; };
using Native = void (*)(Call*);
constexpr where::Place kAbout[] = {where::kPlaceType,
                                   where::kPlaceState,
                                   where::kPlaceShown,
                                   where::kPlaceSpecial,
                                   where::kPlaceCategory};
constexpr int kAbouts = sizeof(kAbout) / sizeof(kAbout[0]), kShown = 2;
Native o_about[kAbouts];
template <int I> void hkAbout(Call* c) {
    if (c->argc < 1 || c->argc > 4 || marinas::byPlace(static_cast<uint32_t>(c->args[0])) < 0) return o_about[I](c);
    uint64_t args[4] = {};
    memcpy(args, c->args, c->argc * sizeof(args[0]));
    args[0] = kGameGarage;
    Call ours{args, c->ret, c->argc, c->retc};
    o_about[I](&ours);
    if (I != kShown || c->argc < 3) return;
    uint32_t shown[3];  // the third is the text of its name: a place's own id
    uint32_t* const out = reinterpret_cast<uint32_t*>(args[2]);
    if (rows::copy(shown, out, sizeof(shown)) && shown[2] == kGameGarage) out[2] = static_cast<uint32_t>(c->args[0]);
}
constexpr Native kOurs[kAbouts] = {&hkAbout<0>, &hkAbout<1>, &hkAbout<2>, &hkAbout<3>, &hkAbout<4>};

// The way from a place up to the top of the map's groups, the place itself first: the map opens the groups on it one by one.
// Ours are in no group, so theirs is the way of one of the game's garages, with our place at its start: of one the player owns
// for an owned one of ours, else of one that is for sale.
struct Path { uint32_t room, count; uint32_t* at; };
static_assert(sizeof(Path) == 0x10);
bool (*o_path)(const uint32_t* place, Path* out);
uint32_t likeOurs(bool owned) {
    constexpr uint32_t kRoom = 64;
    static Entry all[kRoom], mine[kRoom];
    Entries a{}, m{};
    uint8_t found[16] = {};
    const auto get = [&](uint32_t group, Entries& e, Entry* to) {
        o_entries(&e, group, found);
        if (!e.first || e.size != sizeof(Entry) || e.count > kRoom || !rows::copy(to, e.first, e.count * sizeof(Entry))) e.count = 0;
    };
    get(kOwnedGarages, m, mine);
    if (owned) return m.count ? mine[0].place : kGameGarage;
    get(kGarages, a, all);
    for (uint32_t i = 0; i < a.count; i++) {
        bool his = false;
        for (uint32_t k = 0; k < m.count; k++) his |= mine[k].place == all[i].place;
        if (!his) return all[i].place;
    }
    return kGameGarage;
}
bool hkPath(const uint32_t* place, Path* out) {  // one caller: the native the map's script asks
    const int marina = marinas::byPlace(*place);
    if (marina < 0 || !g_made[marina].id) return o_path(place, out);
    const uint32_t ours = *place;
    const uint32_t like = likeOurs(g_made[marina].icon == sale::Icon::owned);
    const bool r = o_path(&like, out);
    if (out->count && out->at) out->at[0] = ours;
    g_sentToOwned = out->count > 1 && out->at && out->at[1] == kOwnedGarages ? ours : 0;
    return r;
}

}  // namespace

const char* onMap() {
    for (int i = 0; i < kAbouts; i++)
        if (const char* why = host::hook(where::rva(kAbout[i]), reinterpret_cast<void*>(kOurs[i]), reinterpret_cast<void**>(&o_about[i]))) return why;
    if (const char* why = over::hook(where::rva(where::kEntries), &hkEntries, &o_entries)) return why;
    return over::hook(where::rva(where::kPath), &hkPath, &o_path);  // last: the map looks for ours only when the rest is in
}

const char* answer() {
    const char* why = over::hook(where::rva(where::kIconOf), &hkIconOf, &o_iconOf);
    return why ? why : over::hook(where::rva(where::kPositionOf), &hkPositionOf, &o_positionOf);
}

void keep(int marina, sale::Icon icon) {
    Made& m = g_made[marina];
    const int32_t old = m.id;
    const bool there = exists(old);
    if (there && m.icon == icon) return;
    if (there) {
        m.id = 0;
        alignas(16) int32_t id[4] = {old};
        host::native(0xB8555AB50D3C3625ull, {reinterpret_cast<uint64_t>(id)});  // REMOVE_BLIP
    }
    m.id = 0, m.icon = icon;
    if (icon == sale::Icon::none) return;
    const marinas::Marina& l = marinas::kAll[marina];
    const int32_t made = static_cast<int32_t>(host::native(0x09692FFDAAB262ACull, {icon == sale::Icon::owned ? kOwned : kForSale, two(l.at.x, l.at.y), two(l.at.z, 0)}));  // BLIP_ADD_FOR_COORDS
    if (!made) return;
    const uint32_t id = static_cast<uint32_t>(made);
    host::native(0xF812ADA38B08B2CDull, {id, kGarage, 0});  // SET_BLIP_SPRITE
    host::native(0xDDBB343E2839E45Eull, {id, l.place});     // _BLIP_SET_TEXT_BY_HASH: the marina's name
    m.id = made;
}

}  // namespace icons
