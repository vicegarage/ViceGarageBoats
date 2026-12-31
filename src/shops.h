// The boat shops: where they are, when their menu opens and what they ask. No game calls here.
#pragma once
#include <cmath>
#include <cstdint>

#include "words.h"

namespace shops {

// Each shop has a garage with its door open (seen 2026-12-21): a boat that fits stands in it on a trailer while the menu is open.
struct Garage {
    float x, y, floor, heading;  // a point inside; heading: towards the open door, degrees, 0 north, turning left. Boats stand nose to the door,
                                 // as cars do (the user, 2026-12-21)
    float cx, cy, cz, tx, ty, tz;  // the camera inside, and what it looks at, for a trailer standing at x, y (chosen from pictures, 2026-12-21)
    float door, back;            // m from x, y to the door, along heading, and to the back wall, the other way (measured 2026-12-21)
    float light = 1;             // how much stronger than usual the work light has to be
    struct { float x, y, z, tx, ty, tz; } whole{};  // where the camera shows the whole boat from, when not from cx, cy, cz; a part's view is still chosen with those
};
// Where a trailer and its boat stand in a garage, along the heading from x, y, from the models' lengths (their own low and high y).
// The boat lies in the middle of the trailer's bed: from its rear to the winch post, 1.2 m short of its front. The two stay at x, y (where the camera
// was chosen for), moved only as far as they must to keep half a metre from the door and from the back wall. fits false: they are too long for
// this garage, and the boat stays in the water.
struct Stand { bool fits; float trailer, boat; };
constexpr float kWinch = 1.2f, kRoom = .5f;
constexpr Stand standIn(const Garage& g, float tLow, float tHigh, float bLow, float bHigh) {
    const float o = (tLow + tHigh - kWinch) / 2 - (bLow + bHigh) / 2;
    const float rear = tLow < bLow + o ? tLow : bLow + o, front = tHigh > bHigh + o ? tHigh : bHigh + o;
    const float lo = -g.back + kRoom - rear, hi = g.door - kRoom - front, at = 0 < lo ? lo : 0 > hi ? hi : 0;
    return {lo <= hi, at, at + o};
}
constexpr float kRadius = 22, kSpeed = 4, kGone = 40;  // m, m/s, m: a wide area in front of the shop (the user, 2026-12-21: not so far in)
struct Shop {
    const char* name;
    float x, y, heading;  // where the boat lies: degrees, 0 north, turning left
    float cam;            // where the camera stands: degrees from the bow, turning left
    Garage garage;
    float out;            // how much farther out, ahead of the bow, it lies while its lights are looked at
    struct { float x, y, z, heading; } onFoot;  // on the ground before the hall: where somebody stands who has sold the boat
    float radius = kRadius;  // smaller where berths are near: driving out of one must not open the menu
};
// Measured in the game with a boat of 9 m in each. Door and back wall (2026-12-21): rays from the spot where nothing stood in the way, and pictures
// along the heading; a little short where the halls are full of things.
// The same in all four (the user, 2026-12-23): nose to the door, about 6 m behind it, the camera on the same side of the door. Lift, North
// Slipway and Piers are one and the same hall (interior C341B34D), North Slipway with its door in the other end; Slipway is another (03BC2F06).
inline constexpr Shop kAll[] = {
    {"Rub 'n' Tug Marine - Lift", -6347, -6285, 290, 35, {-6371.57f, -6261.1f, 1.65f, 250, -6364.36f, -6256.8f, 3.85f, -6373.18f, -6265.83f, 2.95f, 6.3f, 14}, 30, {-6364, -6258, 3, 250}},  // Shoreman Ships Co.
    {"Rub 'n' Tug Marine - Slipway", 738, -1746, 0, 35, {752.15f, -1782.06f, 1.88f, 45, 743.8f, -1782.91f, 4.08f, 755.61f, -1778.45f, 3.18f, 7.3f, 9.9f}, 0, {748, -1772, 3, 45}},  // Versal Marine
    {"Rub 'n' Tug Marine - North Slipway", -1155, 7663, 330, 35, {-1169.26f, 7628.86f, 2.91f, 5.3f, -1176.22f, 7633.53f, 5.11f, -1164.29f, 7629.42f, 4.21f, 7.3f, 10.4f}, 0, {-1172, 7634, 4, 5}},  // Overkeel Boatyard
    {"Rub 'n' Tug Marine - Piers", -6637, 3056, 45, 35, {-6638.78f, 3017.36f, 3.08f, 184, -6631.92f, 3012.53f, 5.28f, -6643.76f, 3016.92f, 4.38f, 6.3f, 14}, 0, {-6628.5f, 3031, 4, 184}},  // Hargrove Service Co.
    // Brian's Boat Works, in the mouth of its channel: farther in the game has a seaplane. Its hall's door stays shut (2026-12-27):
    // from as far out as in the others the whole boat was behind the front wall (2026-12-28).
    {"Rub 'n' Tug Marine - Brian's Marina", -2553, -5757, 0, 35, {-2541, -5835.5f, 3.2f, 0, -2547.5f, -5830.2f, 5.4f, -2536, -5835.4f, 4.5f, 6.3f, 24, 7, {-2547.5f, -5832.5f, 5.4f, -2536, -5835.7f, 4.3f}}, 0, {-2541, -5825, 3.2f, 0}, 15},
};
inline constexpr int kCount = sizeof(kAll) / sizeof(kAll[0]);
// How much farther out, ahead of its bow, a long boat lies than one of 10 m, so that its stern is where that one's is: clear of the ramp and the
// shore (the user, 2026-12-24: the propellers of the large ones were on the ramp).
// At Lift, whose crane stands over a slot that the wide ones do not fit (the Calder lay on its edge), beyond the slot.
// One wider than 8 m past the ends of the piers too (the Calder lay on both at Piers).
constexpr float farther(const Shop& s, float length, float width = 0) { return length > 10.6f ? (length - 10) / 2 + 2 + s.out + (width > 8 ? 12 : 0) : 0; }
// The shops as places on the map, among the game's Pay 'n' Sprays (the user, 2026-12-22: in the map's filters and search, with what a
// Pay 'n' Spray shows). Our own place ids, which are also the texts of their names, named by area as the game names its Pay 'n' Sprays.
// Southwind and Port Gellhorn: the game's shops beside them say so; Tequesta and Millport: the nearest named shops, 1.2-1.7 km away.
inline constexpr uint32_t kPlaces[] = {0x7647B5C1, 0x7647B5C2, 0x7647B5C3, 0x7647B5C4, 0x7647B5C5};
inline constexpr const char* kMapNames[] = {"Rub 'n' Tug Marine - Southwind", "Rub 'n' Tug Marine - Tequesta", "Rub 'n' Tug Marine - Millport",
                                            "Rub 'n' Tug Marine - Port Gellhorn", "Rub 'n' Tug Marine - Key Lento"};
static_assert(sizeof(kPlaces) / sizeof(kPlaces[0]) == kCount && sizeof(kMapNames) / sizeof(kMapNames[0]) == kCount);
// What the map says about them, in place of a Pay 'n' Spray's words. The key is our own text's (joaat "vicegarageboats_shop_about").
inline constexpr uint32_t kAboutKey = 0x2F339D60;
// A Pay 'n' Spray's words about itself, by how far the story is (read 2026-12-22 from the game's text): ours replace them for our shops.
inline constexpr uint32_t kSprayAbout[] = {0x5F9F969A, 0x78438F03, 0x94493FB7, 0xA68F16EC, 0x69C743F8};
inline constexpr char kAbout[] = EN("Boatyard offering repairs for your boats. They also register boats and give them a berth in your nearest marina.");
// Their own group on the map, a row of the Vehicles category beside Mod Shops and Pay 'n' Sprays (the user, 2026-12-22), and its name.
inline constexpr uint32_t kGroup = 0x7647B5C0;  // also the text of its name, as the game's groups have
inline constexpr char kGroupName[] = "Rub 'n' Tug Marine";
// Which shop a place is, or -1.
constexpr int byPlace(uint32_t place) {
    for (int i = 0; i < kCount; i++)
        if (kPlaces[i] == place) return i;
    return -1;
}
// The shop whose menu opens now, or -1. Once it has been open, or could not open, the boat has to leave before it opens again.
class Gate {
public:
    int ask(float x, float y, float speed) {
        int at = 0;
        float d = 1e9f;
        for (int i = 0; i < kCount; i++)
            if (const float m = std::hypot(kAll[i].x - x, kAll[i].y - y); m < d) d = m, at = i;
        if (d > kGone) shut_ = false;
        if (shut_ || d > kAll[at].radius || !(speed <= kSpeed)) return -1;
        shut_ = true;
        return at;
    }
    void shut() { shut_ = true; }
    void open() { shut_ = false; }
private:
    bool shut_ = false;
};

// ---- the trailer a boat stands on in the garage ----
// The game's boat trailers, and the boats it puts on them itself (measured 2026-12-21: model sizes, and how high each boat sits above its trailer).
struct Trailer { uint64_t model; float length, top; bool jetski; };
inline constexpr Trailer kTrailers[] = {
    {0xB237161F01B3A9ADull, 7.35f, .30f, false},  {0x3D4C96A3B2BD14FEull, 8.78f, .44f, false}, {0x5E5E5958D4AD69D2ull, 11.40f, .41f, false},
    {0xE9C20F736C4ECA84ull, 12.95f, .46f, false}, {0xC6046E50D9AAB079ull, 4.96f, .07f, true},
};
struct Pair { uint64_t boat; int trailer; float above; };
inline constexpr Pair kPairs[] = {
    {0x1894B0C683E7E218ull, 1, .59f},  // Squalo
    {0xC82C4ABAAC7897A2ull, 0, .03f},  // Bombora
    {0xE8C66FF6F335D9C2ull, 2, .12f},  // Clarion
    {0x0AF5430C4343839Eull, 3, .20f},  // 500
    {0x9B5FFA9D722EF2D7ull, 3, .89f},  // Rhode
    {0x22E9AE3CD4DC5EFFull, 4, -.38f}, // Hydroblast
};
constexpr float kTallest = 4.6f;  // m from keel to top: a taller boat does not go through the door, it stays in the water
// Sailing boats stay in the water: the model's size leaves the mast out (the Marquis's went through the roof, its keel through the floor).
inline constexpr uint64_t kSailing[] = {0xBACEFD457E065833ull /* Marquis */};
// These stand flat on the garage's floor, without a trailer (the user, 2026-12-24).
inline constexpr uint64_t kOnFloor[] = {0x10880FEC5B245C35ull};  // Airgator
constexpr bool onFloor(uint64_t model) {
    for (const uint64_t m : kOnFloor)
        if (m == model) return true;
    return false;
}
struct OnTrailer { int trailer = -1; float above = 0; };  // above: how much higher than the trailer's own point the boat's is
// low, high: the boat model's lowest and highest point (z), length in m.
constexpr OnTrailer trailerFor(uint64_t model, float length, float low, float high) {
    for (const uint64_t m : kSailing)
        if (m == model) return {};
    for (const Pair& p : kPairs)
        if (p.boat == model) return {p.trailer, p.above};
    if (high - low > kTallest || length <= 0) return {};
    const bool jetski = length < 4.5f;
    int best = -1;
    float off = 1;
    for (int i = 0; i < static_cast<int>(sizeof(kTrailers) / sizeof(kTrailers[0])); i++) {
        if (kTrailers[i].jetski != jetski) continue;
        const float r = length / kTrailers[i].length, d = r > 1.05f ? r - 1.05f : 1.05f - r;
        if (r >= (jetski ? .55f : .7f) && r <= 1.3f && d < off) off = d, best = i;
    }
    if (best < 0) return {};
    return {best, kTrailers[best].top - low - .9f};
}

constexpr float kWhole = .995f;  // of 1, as the game counts: below it there is something to repair
constexpr bool damaged(float body, float engine) { return body < kWhole || engine < kWhole; }
constexpr double root(double v) {
    double r = v > 1 ? v : 1;
    for (int i = 0; i < 40; i++) r = (r + v / r) / 2;
    return r;
}
// The game's own price, measured in its pay and spray and its delivery app (2026-12-21): twice the root of what the vehicle costs new for a
// wrecked body, 96% of that for a dead engine, the two added, by the share that is lost; in steps of $5. body, engine: health from 0 to 1.
constexpr uint32_t repairDollars(float body, float engine, uint32_t price) {
    if (!damaged(body, engine)) return 0;
    const auto lost = [](float h) { return h < 0 ? 1.0 : h > 1 ? 0.0 : 1.0 - h; };
    const uint32_t steps = static_cast<uint32_t>(2 * root(price) * (lost(body) + 0.96 * lost(engine)) / 5 + 0.5);
    return (steps ? steps : 1) * 5;
}

}  // namespace shops
