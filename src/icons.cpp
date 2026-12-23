#include "icons.h"

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "game.h"
#include "host.h"
#include "marinas.h"
#include "over.h"
#include "rows.h"
#include "shops.h"
#include "tables.h"
#include "where.h"

namespace icons {
namespace {

// The game's styles for a garage on sale and for the player's own, and the picture both have.
constexpr uint32_t kForSale = 0xE87FC040, kOwned = 0x493FE1FE, kGarage = 0x79B23F08;

struct Made { std::atomic<int32_t> id; sale::Icon icon; std::atomic<int> free; };  // the id is read by the game's scripts too
Made g_made[marinas::kCount];
std::atomic<int32_t> g_shopIcon[shops::kCount];  // the boat shops' icons: also read by the game's scripts
std::atomic<int32_t> g_groupIcon{0};             // the icon of their group: the map takes its row's picture and name from it
// The boat shops have a group of their own in the map's Vehicles category, and answer as the Pay 'n' Sprays and their group do.
constexpr uint32_t kVehicles = 0xA72CADE0, kPayNSprays = 0x0CFC2E43, kGamePayNSpray = 0xBEA2814C;  // the category; that group; Pay 'n' Spray - Southwind

uint64_t two(float x, float y) {
    uint32_t a, b;
    memcpy(&a, &x, 4), memcpy(&b, &y, 4);
    return a | uint64_t(b) << 32;
}
// Has the player uncovered this part of the map? The game's own question about its fog, with the id it uses itself.
bool uncovered(float x, float y, float z) { return host::native(0x7F9AA9034D23A7FBull, {two(x, y), two(z, 0), 0x36548962}) & 0xFF; }  // _IS_LOCATION_REVEALED_IN_FOW_AREA
bool exists(int32_t id) { return id &&(host::native(0xBF7F4C4E327D05E8ull, {static_cast<uint32_t>(id)}) & 0xFF); }  // DOES_BLIP_EXIST

// What the realty app asks for "Set destination" and "View on map": a place's icon, and its position.
// The game looks these up among its own places only. Never answer its other question, which place an icon is of:
// the code that makes the route then looks that place up in the game's own table without a check, and the game crashes.
int32_t (*o_iconOf)(uint32_t place, int32_t which);
float* (*o_positionOf)(float* out, uint32_t place, uint64_t, uint64_t);

int32_t hkIconOf(uint32_t place, int32_t which) {
    if (const int shop = shops::byPlace(place); shop >= 0) return which > 0 ? 0 : g_shopIcon[shop].load();
    const int marina = marinas::byPlace(place);
    return marina < 0 ? o_iconOf(place, which) : which > 0 ? 0 : g_made[marina].id.load();  // -1: whichever it has
}
float* hkPositionOf(float* out, uint32_t place, uint64_t a, uint64_t b) {
    float* r = o_positionOf(out, place, a, b);
    if (const int shop = shops::byPlace(place); shop >= 0) {
        const shops::Shop& s = shops::kAll[shop];
        out[0] = s.x, out[1] = s.y, out[2] = s.garage.floor, out[3] = s.x;
        return r;
    }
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
    if (group == shops::kGroup) {  // the boat shops' own group: the game is asked for the Pay 'n' Sprays', and gets ours in their place
        static Entry ours[shops::kCount];
        r = o_entries(out, kPayNSprays, found);
        if (!out->first || out->size != sizeof(Entry)) return r;
        uint32_t n = 0;
        for (int i = 0; i < shops::kCount; i++)
            if (const shops::Shop& s = shops::kAll[i]; g_shopIcon[i]) ours[n++] = {shops::kPlaces[i], 1, 0, s.x, s.y, s.garage.floor, s.x};
        out->first = ours, out->count = n;
        return r;
    }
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
// same answers, so for ours it is asked about one of those; for a boat shop, about a Pay 'n' Spray. All of these only read.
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
// The place whose card the map makes: it asks what to show first, then the rest, for its spots and vehicles. What it highlights (g_focus)
// comes before that or after it (seen 2026-12-22), so it can still be the place before.
std::atomic<uint32_t> g_card{0};
template <int I> void hkAbout(Call* c) {
    if (c->argc < 1 || c->argc > 4) return o_about[I](c);
    const uint32_t place = static_cast<uint32_t>(c->args[0]);
    if (I == kShown) g_card = place;
    const bool group = place == shops::kGroup, shop = group || shops::byPlace(place) >= 0;
    if (!shop && marinas::byPlace(place) < 0) return o_about[I](c);
    const uint32_t like = group ? kPayNSprays : shop ? kGamePayNSpray : kGameGarage;
    uint64_t args[4] = {};
    memcpy(args, c->args, c->argc * sizeof(args[0]));
    args[0] = like;
    Call ours{args, c->ret, c->argc, c->retc};
    o_about[I](&ours);
    if (!shop) {  // a marina: its name, in what the map is shown
        uint32_t shown[3];
        uint32_t* const out = c->argc >= 3 ? reinterpret_cast<uint32_t*>(args[2]) : nullptr;
        if (I == kShown && out && rows::copy(shown, out, sizeof(shown)) && shown[2] == like) out[2] = place;
        return;
    }
    // A boat shop or their group: in what the game wrote, the words of the one it is like become theirs. The group's own id is
    // the text of its name, as the game's are ("Pay 'n' Sprays" is 0CFC2E43, and 8CB0CA9B too); a shop's is its id, and our words about it.
    // Only PlaceShown writes ids: 24 bytes at its third argument (read from its worker, game+450DFF0). The others answer in ret, or
    // PlaceCategory one byte; what lies after an answer is the script's own memory and is never touched.
    constexpr int kWords = 6;
    if (I != kShown || c->argc < 3) return;
    uint32_t w[kWords];
    uint32_t* const out = reinterpret_cast<uint32_t*>(args[2]);
    if (args[2] < 0x10000 || args[2] >= 0x800000000000ull || !rows::copy(w, out, sizeof(w))) return;
    {
        for (int i = 0; i < kWords; i++) {
            if (group && (w[i] == kPayNSprays || w[i] == 0x8CB0CA9B)) out[i] = shops::kGroup;
            if (!group && w[i] == like) out[i] = place;
            if (!group)
                for (const uint32_t say : shops::kSprayAbout)
                    if (w[i] == say) out[i] = shops::kAboutKey;
        }
    }
}
constexpr Native kOurs[kAbouts] = {&hkAbout<0>, &hkAbout<1>, &hkAbout<2>, &hkAbout<3>, &hkAbout<4>};

// The map's questions about a group or place by its id, from its scripts. For the boat shops' group and the shops, the game is asked
// about the Pay 'n' Sprays' group or one of their shops; the answers are its own, but for names and icons.
// The first argument is the id in its low 32 bits.
uint32_t idOf(const Call* c) { return c->argc >= 1 ? static_cast<uint32_t>(c->args[0]) : 0; }
void askAs(Native o, Call* c, uint32_t as) {
    uint64_t args[4] = {};
    memcpy(args, c->args, (c->argc < 4 ? c->argc : 4) * sizeof(args[0]));
    args[0] = as;
    Call ours{args, c->ret, c->argc, c->retc};
    o(&ours);
}
uint32_t likeOf(uint32_t id) { return id == shops::kGroup ? kPayNSprays : shops::byPlace(id) >= 0 ? kGamePayNSpray : 0; }
// Asked as the one it is like; in what the game wrote back, that one's id becomes ours (an id is also the text of a name).
void askSwapped(Native o, Call* c) {
    const uint32_t id = idOf(c), like = likeOf(id);
    if (!like) return o(c);
    uint64_t args[4] = {};
    memcpy(args, c->args, (c->argc < 4 ? c->argc : 4) * sizeof(args[0]));
    args[0] = like;
    Call ours{args, c->ret, c->argc, c->retc};
    o(&ours);
    // Its one user, LocationCoords, writes 16 bytes at its second argument (game+3E94A60), and only when it knows the place.
    constexpr int kWords = 4;
    uint32_t w[kWords];
    uint32_t* const out = c->argc >= 2 ? reinterpret_cast<uint32_t*>(args[1]) : nullptr;
    if (!(c->ret && (c->ret[0] & 0xFF)) || args[1] < 0x10000 || args[1] >= 0x800000000000ull || !rows::copy(w, out, sizeof(w))) return;
    for (int i = 0; i < kWords; i++)
        if (w[i] == like || (id == shops::kGroup && w[i] == 0x8CB0CA9B)) out[i] = id;
}

// The place the map shows: it says so when it highlights one and when one has been looked at. names.cpp asks it.
std::atomic<uint32_t> g_focus{0};

// Which place an icon is of, asked by the map's scripts when the cursor is on one: with an answer the map shows all it knows about the
// place, without one only the icon's name. Only these two natives answer for ours, never the function under them (see hkIconOf).
uint32_t placeOf(int32_t icon) {
    if (icon <= 0) return 0;
    for (int i = 0; i < marinas::kCount; i++)
        if (g_made[i].id == icon) return marinas::kAll[i].place;
    for (int i = 0; i < shops::kCount; i++)
        if (g_shopIcon[i] == icon) return shops::kPlaces[i];
    return 0;
}
Native o_placeOf[2];
template <int I> void hkPlaceOf(Call* c) {
    const uint32_t place = c->argc >= 1 && c->ret ? placeOf(static_cast<int32_t>(c->args[0])) : 0;
    if (!place) return o_placeOf[I](c);
    c->ret[0] = place;
}

// What the map says of a garage's spots, for the marinas: how many there are when it is for sale, how many are free or that it is full when
// it is the player's. Their berths are no spots to the game (tables.cpp), so it is told of them only for the marina's card; the
// words "parking spots" become berths in names.cpp.
Native o_spots, o_free, o_flags;
int shownMarina(const Call* c) {
    const uint32_t id = idOf(c);
    return c->ret && id == g_card ? marinas::byPlace(id) : -1;
}
void hkSpots(Call* c) {  // answers a list: where, how many, the size of one
    const int marina = shownMarina(c);
    const void* const berths = marina < 0 ? nullptr : tables::berthPoints(marina);
    if (!berths) return o_spots(c);
    c->ret[0] = reinterpret_cast<uint64_t>(berths), c->ret[1] = static_cast<uint32_t>(marinas::kAll[marina].count) | 0x40ull << 32;
}
void hkFree(Call* c) {  // the low byte: the free ones, 255 for none
    const int marina = shownMarina(c);
    o_free(c);
    if (marina >= 0 && g_made[marina].icon == sale::Icon::owned && g_made[marina].free > 0) c->ret[0] = static_cast<uint32_t>(g_made[marina].free);
}
// The picture beside each vehicle in a garage: a car or a motorcycle. For the boats in a marina the game picks the car. All cards share one
// icon with the car, made for the first and kept (seen 2026-12-22), so it gets the boat for a marina's card and the car back for the next.
Native o_picture, o_styled;
constexpr uint32_t kCar = 0x682549AA, kBoat = 0x525CC367, kInCard = 0xC8A4C90E;  // blip_car, blip_boat; the style of the icons in a card
std::atomic<int32_t> g_newest{0}, g_shared{0};                                       // the last icon made with that style; the one with the car
void hkStyled(Call* c) {
    const bool inCard = c->argc >= 1 && static_cast<uint32_t>(c->args[0]) == kInCard;
    o_styled(c);
    if (inCard && c->ret) g_newest = static_cast<int32_t>(c->ret[0]);
}
void picture(Call* c, int32_t id, uint32_t what, uint64_t more) {
    uint64_t args[3] = {static_cast<uint32_t>(id), what, more};
    Call ours{args, c->ret, 3, c->retc};
    o_picture(&ours);
}
void hkPicture(Call* c) {
    const int32_t id = static_cast<int32_t>(idOf(c));
    if (c->argc != 3 || static_cast<uint32_t>(c->args[1]) != kCar || !id || id != g_newest) return o_picture(c);
    g_shared = id;
    picture(c, id, marinas::byPlace(g_card) < 0 ? kCar : kBoat, c->args[2]);
}

void hkFlags(Call* c) {  // asked for every card of an owned garage, before its vehicles. A full marina answers as a full garage of the game's
    const int marina = shownMarina(c);
    if (const int32_t id = g_shared; id && idOf(c) == g_card) {  // the game leaves an icon that is gone alone
        uint64_t none[2] = {};
        Call paint{nullptr, none, 0, 0};
        picture(&paint, id, marina < 0 ? kCar : kBoat, 1);
    }
    o_flags(c);
    if (marina >= 0 && g_made[marina].icon == sale::Icon::owned && !g_made[marina].free) c->ret[0] = 0x1081;
}

// The groups in a category: an object of the game's with the ids in it (seen 2026-12-22: +8 count, +0xC room, +0x10 size 4, from +0x28
// the ids). It is the game's own list, kept: writing ours into it made the game stop (seen 2026-12-22). The map's script gets a copy
// with ours among the Vehicles' own groups.
Native o_members;
void hkMembers(Call* c) {
    o_members(c);
    if (idOf(c) != kVehicles || c->argc > 4 || !c->ret || !c->ret[0]) return;
    bool any = false;  // as the game's own groups: not in the list before one of its places is
    for (const std::atomic<int32_t>& icon : g_shopIcon) any |= icon != 0;
    if (!any) return;
    constexpr uint32_t kMost = 24;
    alignas(16) static uint8_t copy[0x28 + 4 * kMost];
    const uint8_t* const list = reinterpret_cast<const uint8_t*>(c->ret[0]);
    uint32_t head[3];
    if (!rows::copy(head, list + 8, sizeof(head)) || head[2] != 4 || head[0] > head[1] || head[0] >= kMost) return;
    if (!rows::copy(copy, list, 0x28 + 4 * head[0])) return;
    uint32_t* const ids = reinterpret_cast<uint32_t*>(copy + 0x28);
    for (uint32_t i = 0; i < head[0]; i++)
        if (ids[i] == shops::kGroup) return;
    uint32_t at = head[0];  // right after the Pay 'n' Sprays, so that the two sit together (the user, 2026-12-22); else at the end
    for (uint32_t i = 0; i < head[0]; i++)
        if (ids[i] == kPayNSprays) at = i + 1;
    for (uint32_t i = head[0]; i > at; i--) ids[i] = ids[i - 1];
    ids[at] = shops::kGroup;
    const uint32_t n = head[0] + 1;
    memcpy(copy + 8, &n, 4), memcpy(copy + 0xC, &n, 4);
    c->ret[0] = reinterpret_cast<uint64_t>(copy);
}
// Where a group or place is; whether it is discovered or new: as the one it is like.
Native o_coords, o_discovered, o_unseen;
void hkCoords(Call* c) { askSwapped(o_coords, c); }
void hkDiscovered(Call* c) { const uint32_t like = likeOf(idOf(c)); like ? askAs(o_discovered, c, like) : o_discovered(c); }
void hkUnseen(Call* c) { const uint32_t like = likeOf(idOf(c)); like ? askAs(o_unseen, c, like) : o_unseen(c); }
// The icon of a group or place: ours.
Native o_blipFor;
void hkBlipFor(Call* c) {
    const uint32_t id = idOf(c);
    const int shop = shops::byPlace(id);
    if ((id != shops::kGroup && shop < 0) || !c->ret) return o_blipFor(c);
    const int32_t icon = id == shops::kGroup ? g_groupIcon.load() : g_shopIcon[shop].load();
    if (!icon) return o_blipFor(c);
    c->ret[0] = static_cast<uint32_t>(icon);
}
Native o_highlight, o_viewed;
// ---- the boat shops' own filter ----
// What the map draws while a group is open (seen 2026-12-22): the map's screen looks the group's record up in its lists (the function
// hooked here: the lists, their number, a list's key, the group's id) and draws only the icons the record names. A record is 0x28
// bytes: +00 the id, +18 its items, +20 their number (u16). An item is 0x28 too: +00 and +04 a kind of icon (an icon's style says
// which kind it is), +08 the pictures of that kind that are kept (u32 each; none: all of them), +10 their number and room (u16 each).
// The Pay 'n' Sprays' record has two items every record has, and the roadside services' kind with the one picture
// blip_store_paynspray; the Mod Shops' has their kind with every picture. A group without a record gets its category's record.
// Ours is a copy of the Pay 'n' Sprays' whose third item is the mod shops' kind (our icons' style) with the anchor only.
// The copy is never freed: the map's screen keeps the address of the record it draws from.
// The game opens a group only when it knows it. Ours it does not know, and a row of ours in its table of groups stopped the game
// at the next load of a save (seen 2026-12-22). So the game is told to open the Pay 'n' Sprays' group when the map's script opens
// ours (hkViewed), and while ours is the open one, the record asked for under the Pay 'n' Sprays' id is ours.
std::atomic<bool> g_oursOpen{false};
constexpr uint32_t kSprayPicture = 0x40523E2E, kAnchor = 0xB3C891A9;  // blip_store_paynspray, blip_store_mod_boat
constexpr uint32_t kModShopKind = 0xCE2897C4;
constexpr uint32_t kRecord = 0x28, kMaxItems = 8;
struct Filter { const uint8_t* from; uint8_t record[kRecord]; uint8_t items[kMaxItems][kRecord]; uint32_t picture[4]; };
constexpr int kFilters = 4;  // the map has three lists, and one of them has the groups
Filter* g_filters = nullptr;
using FindRecord = uint8_t* (*)(void* lists, uint16_t count, uint32_t key, uint32_t id);
FindRecord o_record;
// Our group's record, made from the Pay 'n' Sprays' `from`: null when that one is not as expected (then the category's is drawn).
uint8_t* filterOf(const uint8_t* from) {
    if (!g_filters && !(g_filters = reinterpret_cast<Filter*>(rows::memory(sizeof(Filter) * kFilters)))) return nullptr;
    Filter* f = nullptr;
    for (int i = 0; i < kFilters && !f; i++) {
        if (g_filters[i].from == from) return g_filters[i].record;
        if (!g_filters[i].from) f = &g_filters[i];
    }
    if (!f) return nullptr;
    Filter made{};
    const uint8_t* items;
    uint16_t n;
    if (!rows::copy(made.record, from, kRecord)) return nullptr;
    memcpy(&items, made.record + 0x18, 8), memcpy(&n, made.record + 0x20, 2);
    if (!items || !n || n > kMaxItems || !rows::copy(made.items, items, n * kRecord)) return nullptr;
    int ours = -1;
    for (uint16_t i = 0; i < n && ours < 0; i++) {
        const uint32_t* pictures;
        uint16_t k;
        uint32_t first;
        memcpy(&pictures, made.items[i] + 8, 8), memcpy(&k, made.items[i] + 0x10, 2);
        if (pictures && k == 1 && rows::copy(&first, pictures, 4) && first == kSprayPicture) ours = i;
    }
    if (ours < 0) return nullptr;
    const uint32_t id = shops::kGroup;
    memcpy(made.record, &id, 4);
    memcpy(made.items[ours], &kModShopKind, 4), memcpy(made.items[ours] + 4, &kModShopKind, 4);
    made.picture[0] = kAnchor;
    *f = made;
    const uint32_t* const picture = f->picture;  // the addresses inside the copy
    const uint8_t* const first = f->items[0];
    memcpy(f->items[ours] + 8, &picture, 8), memcpy(f->record + 0x18, &first, 8);
    f->from = from;  // last: from then on it is found
    return f->record;
}
uint8_t* hkRecord(void* lists, uint16_t count, uint32_t key, uint32_t id) {
    uint8_t* const game = o_record(lists, count, key, id);
    if (id != kPayNSprays || !game || !g_oursOpen) return game;
    uint8_t* const ours = filterOf(game);
    return ours ? ours : game;
}

void hkHighlight(Call* c) {
    g_focus = idOf(c);
    if (!g_focus) g_card = 0;  // nothing any more, or the map was closed
    o_highlight(c);
}
void hkViewed(Call* c) {
    const uint32_t id = idOf(c);
    const bool group = id == shops::kGroup;
    g_focus = id;
    if (group || shops::byPlace(id) < 0) g_oursOpen = group;  // one of our shops is looked at inside the group and outside it
    group ? askAs(o_viewed, c, kPayNSprays) : o_viewed(c);
}
// The text of a group's or place's name.
Native o_nameHash;
void hkNameHash(Call* c) {
    const uint32_t id = idOf(c), like = likeOf(id);
    if (!like || c->argc < 2) return o_nameHash(c);
    askAs(o_nameHash, c, like);
    uint32_t* const out = reinterpret_cast<uint32_t*>(c->args[1]);
    if (c->ret && (c->ret[0] & 0xFF)) out[0] = id;  // the id is the text of its name
}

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
    if (const int shop = shops::byPlace(*place); shop >= 0 && g_shopIcon[shop]) {  // a boat shop: the way of a Pay 'n' Spray
        const uint32_t ours = *place;
        const bool r = o_path(&kGamePayNSpray, out);
        if (out->count && out->at) out->at[0] = ours;
        if (out->count > 1 && out->at && out->at[1] == kPayNSprays) out->at[1] = shops::kGroup;
        return r;
    }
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
    const struct { where::Place at; Native ours; Native* theirs; } natives[] = {{where::kLocationCoords, &hkCoords, &o_coords},
                                                                              {where::kLocationDiscovered, &hkDiscovered, &o_discovered},
                                                                              {where::kLocationUnseen, &hkUnseen, &o_unseen},
                                                                              {where::kBlipForLocation, &hkBlipFor, &o_blipFor},
                                                                              {where::kLocationNameHash, &hkNameHash, &o_nameHash},
                                                                              {where::kHighlightLocation, &hkHighlight, &o_highlight},
                                                                              {where::kViewedLocation, &hkViewed, &o_viewed},
                                                                              {where::kEstateSpots, &hkSpots, &o_spots},
                                                                              {where::kEstateFree, &hkFree, &o_free},
                                                                              {where::kPlaceFlags, &hkFlags, &o_flags},
                                                                              {where::kBlipPicture, &hkPicture, &o_picture},
                                                                              {where::kIconWithStyle, &hkStyled, &o_styled},
                                                                              {where::kPlaceOfBlip, &hkPlaceOf<0>, &o_placeOf[0]},
                                                                              {where::kPlaceOfBlipAndIndex, &hkPlaceOf<1>, &o_placeOf[1]},
                                                                              {where::kGroupMembers, &hkMembers, &o_members}};  // last: then the group is seen
    for (const auto& n : natives)
        if (const char* why = host::hook(where::rva(n.at), reinterpret_cast<void*>(n.ours), reinterpret_cast<void**>(n.theirs))) return why;
    if (const char* why = over::hook(where::rva(where::kFilterRecord), &hkRecord, &o_record)) return why;
    return over::hook(where::rva(where::kPath), &hkPath, &o_path);  // last: the map looks for ours only when the rest is in
}


uint32_t focus() { return g_focus; }
uint32_t card() { return g_card; }

const char* answer() {
    const char* why = over::hook(where::rva(where::kIconOf), &hkIconOf, &o_iconOf);
    return why ? why : over::hook(where::rva(where::kPositionOf), &hkPositionOf, &o_positionOf);
}

void keep(int marina, sale::Icon icon, int free) {
    Made& m = g_made[marina];
    const int32_t old = m.id;
    const bool there = exists(old), full = icon == sale::Icon::owned && !free, was = m.icon == sale::Icon::owned && !m.free;
    constexpr uint32_t kFull = 0xAAFEF267;  // the car beside the icon of a garage of the game's with no free spot
    m.free = free;
    if (there && m.icon == icon) {
        if (full != was) host::native(full ? 0x40E921D099D2C9B5ull : 0xC2873E904FA62842ull, {static_cast<uint32_t>(old), kFull});  // BLIP_ADD_MODIFIER, BLIP_REMOVE_MODIFIER
        return;
    }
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
    if (full) host::native(0x40E921D099D2C9B5ull, {id, kFull});
    m.id = made;
}

// The boat shops' icons, each from when the player has uncovered its part of the map, as the game's own shops: without its icon a shop is
// not in the map's list either. The game drops icons when a save is loaded, so each one is looked for now and then and made again when it is gone.
// The ids are kept where the next copy of the mod finds them after a hot reload, so that it does not add a second set.
void keepShops() {
    // The shops' icons have the style of the game's mod shops: those of its Pay 'n' Sprays are not drawn for ours (seen 2026-12-22).
    // The group's icon has that style, so that it is not drawn on the map: the map's list takes the group's picture and name from it.
    constexpr uint32_t kShopStyle = 0x87F0F086, kGroupStyle = 0x21EF9AE7;
    constexpr uint32_t kSprite = 0xB3C891A9;  // blip_store_mod_boat: the anchor in the game's texture set "blips"
    constexpr char kKept[] = "ViceGarageBoats-shopicons";
    constexpr int kIcons = shops::kCount + 1;  // the shops', then the group's
    std::atomic<int32_t>* const ids[kIcons] = {&g_shopIcon[0], &g_shopIcon[1], &g_shopIcon[2], &g_shopIcon[3], &g_groupIcon};
    static_assert(shops::kCount == 4);
    static bool read = false;
    static DWORD at = 0;
    if (!read) {
        read = true;
        char t[96] = "";
        if (GetEnvironmentVariableA(kKept, t, sizeof(t))) {
            char* p = t;
            for (std::atomic<int32_t>* id : ids) *id = static_cast<int32_t>(strtol(p, &p, 10));
        }
    }
    const DWORD now = GetTickCount();
    if (now - at < 1000) return;  // once a second is soon enough after a load
    at = now;
    bool changed = false;
    for (int i = 0; i < kIcons; i++) {
        const shops::Shop& s = shops::kAll[i < shops::kCount ? i : 0];
        const bool group = i == shops::kCount, there = *ids[i] > 0 && exists(*ids[i]);
        if (!group && !uncovered(s.x, s.y, s.garage.floor)) {  // it can also be covered again: an earlier save was loaded
            if (!*ids[i]) continue;
            alignas(16) int32_t id[4] = {*ids[i]};
            *ids[i] = 0, changed = true;
            if (there) host::native(0xB8555AB50D3C3625ull, {reinterpret_cast<uint64_t>(id)});  // REMOVE_BLIP
            continue;
        }
        if (there) continue;
        const int32_t made = static_cast<int32_t>(host::native(0x09692FFDAAB262ACull, {group ? kGroupStyle : kShopStyle, two(s.x, s.y), two(s.garage.floor, 0)}));  // BLIP_ADD_FOR_COORDS
        *ids[i] = made > 0 ? made : 0, changed = true;
        if (made <= 0) continue;
        host::native(0xF812ADA38B08B2CDull, {static_cast<uint32_t>(made), kSprite, 0});  // SET_BLIP_SPRITE
        host::native(0xDDBB343E2839E45Eull, {static_cast<uint32_t>(made), group ? shops::kGroup : shops::kPlaces[i]});  // _BLIP_SET_TEXT_BY_HASH: names.cpp's
    }
    if (!changed) return;
    char t[96];
    int n = 0;
    for (const std::atomic<int32_t>* id : ids) n += snprintf(t + n, sizeof(t) - n, "%d ", id->load());
    SetEnvironmentVariableA(kKept, t);
}

}  // namespace icons
