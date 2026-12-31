// Scuba gear that stays on a boat (the user, 2026-12-27): what is on, and where. The fishing rods are the game's own: rods.h. No calls of the game here: tests/carried_test.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "sight.h"
#include "upgrades.h"

namespace carried {

enum Gear : int { kScuba, kGears };
constexpr int kSpots = 5;  // places on one boat to choose from; the gear is in one of them
constexpr int kMost = 8;  // things for one gear of a boat: each is an object of its own in the world
// The game's or our own model by its name; metres and degrees on the boat's axes: x right, y ahead, z up from the boat's own point. The turns as the game takes them for
// something fixed to a vehicle: first roll (round y), then pitch (round x), then yaw (round z), each round the boat's axes (measured 2026-12-27).
struct Prop { const char* model; float x, y, z, pitch, roll, yaw; };
// A line of the list. The first that fits counts, so those with a condition stand before the plain one. A condition: that item in that slot of the boat (one of the items there, where
// a slot takes several, as Deck Gear does), or kAny (something
// is in the slot), or kEmpty; slot 0: none. count 0: with that on the boat there is no room for it, and it is not shown.
// spot: which of the places to choose from, 0 to kSpots - 1; it is what a save holds, so a spot keeps its number for good. name: what the shop calls it, on the plain line of a spot.
constexpr uint32_t kAny = 0xFFFFFFFF, kEmpty = 0xFFFFFFFE;
struct Place { uint32_t boat; Gear gear; uint32_t slot, item, slot2, item2; int count; Prop props[kMost]; int spot = 0; const char* name = nullptr; };

template <class Each>  // each(slot, f): f(item) for every item there
const Place* find(const Place* all, int n, uint32_t boat, Gear gear, int spot, const Each& each) {
    const auto fits = [&](uint32_t slot, uint32_t item) {
        if (!slot) return true;
        bool some = false, that = false;
        each(slot, [&](uint32_t has) { some = true, that |= has == item; });
        return item == kAny ? some : item == kEmpty ? !some : that;
    };
    for (int i = 0; i < n; i++)
        if (all[i].boat == boat && all[i].gear == gear && all[i].spot == spot && fits(all[i].slot, all[i].item) && fits(all[i].slot2, all[i].item2)) return &all[i];
    return nullptr;
}

// Where the shop's camera looks for it: the middle of its things, and best from the side of the boat they are on, from above. Things far from the first, as on the
// other side, don't count: with both sides in view none of them could be made out.
inline sight::Focus focusOf(const Place& p) {
    if (!p.count) return {};
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (int i = 0; i < p.count; i++) {
        const Prop& a = p.props[i];
        if (std::hypot(a.x - p.props[0].x, a.y - p.props[0].y) > 1.2f) continue;
        const float at[3] = {a.x, a.y, a.z + .3f};  // own points are at the lower end of nearly all of them
        for (int k = 0; k < 3; k++) lo[k] = std::min(lo[k], at[k]), hi[k] = std::max(hi[k], at[k]);
    }
    const sight::Vec c{(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2};
    const float r = std::max({hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]}) / 2 + .4f, flat = std::max(std::hypot(c.x, c.y), .01f);
    sight::Focus f{static_cast<int16_t>(c.x * 100), static_cast<int16_t>(c.y * 100), static_cast<int16_t>(c.z * 100), static_cast<uint8_t>(std::min(r * 10, 255.f)), 0};
    for (int v = 0; v < sight::kViews; v++) {
        const float t = sight::kCameras[v].turn * sight::kDegree, side = (-std::sin(t) * c.x + std::cos(t) * c.y) / flat;
        f.seen |= static_cast<uint64_t>(std::lround(6 + 4 * side + (sight::kCameras[v].up > 30 ? 5 : 0))) << (4 * v);
    }
    return f;
}

// The game puts its own prompt ("SCUBA GEAR", then "CLOTHES") on this model wherever it stands, and changes the character. In the shop that prompt would lie over the menu
// and answer to the same button, so there the boat has the game's other vest, which looks alike and has none.
constexpr const char* kVest = "prop_am_equipment_diving_01a";
constexpr const char* kVestInShop = "prop_am_con_bag_player_scuba_01a";
inline const char* modelOf(const Prop& p, bool shop) { return shop && !std::strcmp(p.model, kVest) ? kVestInShop : p.model; }

// Kept with what else was bought for the boat (upgrades.h), in slots the game does not know.
constexpr uint32_t kSlot[kGears] = {0x56474753};
constexpr uint32_t kOn = 2;  // at the first spot; the others follow
constexpr bool isGear(uint32_t slot) { return slot == kSlot[kScuba]; }
inline int spotOf(const upgrades::Boat& b, Gear g) {  // -1: not on the boat
    const uint32_t v = b.in(kSlot[g]);
    return v >= kOn && v < kOn + kSpots ? static_cast<int>(v - kOn) : -1;
}
inline bool has(const upgrades::Boat& b, Gear g) { return spotOf(b, g) >= 0; }
inline bool choose(upgrades::Boat& b, Gear g, int spot) {  // -1: off. One slot, so never two of them. False: no room for one more
    if (spot >= 0 && spot < kSpots) return b.put(kSlot[g], kOn + spot);
    return b.clear(kSlot[g]), true;
}

}  // namespace carried
