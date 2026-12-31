// Fishing rods for a boat: the game's own, in the boat's own holders. No calls of the game here: tests/rods_test.cpp.
// The game has a slot (kSlot) whose items put rods into the holders of twelve boats (found and tried 2026-12-28): the player takes one out with the game's own button, fishes,
// and puts it back with it. So the shop only has to put that item on, as any other part, and the save, a delivery and the boat made anew go by themselves.
// Only holders that took a rod back are in the list. Some of these items also bring a small thing, such as a cool box.
#pragma once
#include <cmath>
#include <cstdint>

#include "carried_rules.h"
#include "words.h"

namespace rods {

constexpr uint32_t kSlot = 0xF225A922;
constexpr int kSets = 5;   // the most there are for one boat
constexpr int kRods = 7;   // the most in one set
struct At { float x, y, z; };  // the grip, metres on the boat's axes: x right, y ahead, z up
// One choice in the shop. name: null for an item that puts the same rods into the same holders as the set before it: a boat can come with that one, and it counts as that set.
struct Set { uint32_t boat, item; const char* name; int count; At at[kRods]; };

// The list: made by docs/traces/2026-12-28_usable-rods/env3/genrods.py, not by hand.
inline constexpr Set kAll[] = {
    // squalo
    {0x090E2137, 0x173B4716, EN("Both sides"), 2, {{1.4f, -2.36f, 1.07f}, {-1.49f, -2.34f, .88f}}},
    {0x090E2137, 0x663A971A, nullptr, 2, {{1.46f, -2.4f, .96f}, {-1.48f, -2.33f, .9f}}},
    {0x090E2137, 0x27C16F4A, EN("Beside the seat"), 1, {{.18f, -2.01f, .72f}}},
    // bombora
    {0xDD431655, 0x4CD84F6F, EN("Right side"), 1, {{.86f, 1.11f, .45f}}},
    {0xDD431655, 0xACB08F1E, nullptr, 1, {{.89f, 1.09f, .47f}}},
    {0xDD431655, 0x561761ED, EN("Left side"), 1, {{-.88f, 1.09f, .48f}}},
    // lurepredator
    {0xE4CBF4DE, 0x4744374D, EN("Both sides"), 2, {{1.15f, -2.06f, .99f}, {-1.23f, -2.02f, 1.05f}}},
    {0xE4CBF4DE, 0x00D40EFA, EN("Right side"), 2, {{1.14f, -1.99f, 1.24f}, {.99f, .88f, 1.18f}}},
    {0xE4CBF4DE, 0xF2A5E90A, EN("Console and right side"), 2, {{1.14f, -2.01f, .88f}, {.45f, .06f, .82f}}},
    // nepa
    {0x817B35AF, 0xC068D685, EN("Right side"), 1, {{.93f, -1.8f, .76f}}},
    {0x817B35AF, 0x6E27B200, nullptr, 1, {{.87f, -1.81f, .79f}}},
    {0x817B35AF, 0x651C9FEA, nullptr, 1, {{.91f, -1.8f, .78f}}},
    // dinghy
    {0x4100255F, 0x9CD8CA96, EN("Right side"), 1, {{.61f, 2.17f, .51f}}},
    {0x4100255F, 0xC932234C, nullptr, 1, {{.62f, 2.15f, .6f}}},
    {0x4100255F, 0xAA1AE51A, nullptr, 1, {{.61f, 2.18f, .45f}}},
    // hemming
    {0x86C1DB22, 0x1CC22348, EN("Both sides"), 2, {{1.66f, -4.68f, .82f}, {-1.72f, -3.27f, .76f}}},
    {0x86C1DB22, 0x7314CFEC, EN("Left side"), 2, {{-1.62f, -4.68f, .81f}, {-1.68f, -3.28f, .79f}}},
    {0x86C1DB22, 0x7D41E446, EN("Stern and right side"), 2, {{1.73f, -3.25f, .8f}, {-.75f, -6.23f, .71f}}},
    // rhode
    {0x9ACF6D9C, 0x3E82942A, EN("All around"), 7, {{1.89f, -5.37f, .58f}, {1.95f, -3.58f, .63f}, {2.02f, .24f, 1.01f}, {2.06f, 2.31f, 1.25f}, {-1.94f, -4.12f, .64f}, {-1.85f, -3.33f, .16f}, {-1.8f, 4.22f, 1.52f}}},
    {0x9ACF6D9C, 0xB68D57AE, EN("Left side"), 1, {{-1.86f, -3.33f, .15f}}},
    {0x9ACF6D9C, 0x865F79FB, nullptr, 1, {{-1.81f, -3.33f, -.09f}}},
    {0x9ACF6D9C, 0xDD4C5CDF, EN("Right side"), 1, {{1.94f, -3.57f, .63f}}},
    // skivvy
    {0x4D6DE464, 0xECCD8A35, EN("Left side"), 2, {{-.92f, -1.18f, .57f}, {-.93f, .49f, .63f}}},
    {0x4D6DE464, 0x729B93F0, EN("Right side"), 2, {{.99f, -1.21f, .84f}, {.94f, .46f, .81f}}},
    {0x4D6DE464, 0xFF0A2EAE, EN("Both sides"), 2, {{1.01f, .44f, .5f}, {-.95f, .48f, .72f}}},
    {0x4D6DE464, 0xCE8634EC, EN("One, left side"), 1, {{-.96f, -1.13f, .99f}}},
    // shasa
    {0xAC74C599, 0x9EEF7BB7, EN("Right side"), 2, {{1.2f, -2.62f, 1.34f}, {1.28f, -2.39f, 1.25f}}},
    {0xAC74C599, 0x90A0DF1A, nullptr, 2, {{1.26f, -2.63f, 1.29f}, {1.24f, -2.39f, 1.39f}}},
    // seaenchantress
    {0x183E006D, 0x1591F351, EN("Right side"), 2, {{1.86f, -2.71f, 2.02f}, {1.85f, -2.46f, 2.09f}}},
    {0x183E006D, 0x0389CF41, nullptr, 2, {{1.86f, -2.59f, 2.06f}, {1.87f, -2.51f, 2}}},
    // torlan
    {0x64E480BD, 0x2B9BDBB1, EN("Stern, left"), 2, {{-2.05f, -4.87f, 1.77f}, {-2.08f, -4.65f, 1.8f}}},
    {0x64E480BD, 0xF8F8766B, EN("Stern, right"), 2, {{2.07f, -4.88f, 1.76f}, {2.06f, -4.77f, 1.8f}}},
    // tao
    {0x523624C2, 0xAA341C88, EN("Console, left"), 2, {{-.42f, 1.13f, .43f}, {-.44f, 1.24f, .43f}}},
    {0x523624C2, 0x1877790D, EN("Console, right"), 1, {{.42f, 1.29f, .43f}}},
};

inline const Set* set(uint32_t boat, int n) {  // the n-th choice for that boat; null: there are not so many
    for (const Set& s : kAll)
        if (s.boat == boat && s.name && n-- == 0) return &s;
    return nullptr;
}
inline int which(uint32_t boat, uint32_t item) {  // which choice is on a boat with that item in the slot; -1: none
    int n = -1;
    for (const Set& s : kAll) {
        if (s.boat != boat) continue;
        n += !!s.name;
        if (s.item == item) return n;
    }
    return -1;
}
// Where the shop's camera looks: at the rods near the first. They stand in the boat's side and stick up from it, so from beside the boat and low: from above a roof is in the way.
// But one that hangs low on the inside of the hull (the Rhode has such): over the deck, from the other side but the same end.
inline sight::Focus focusOf(const Set& s) {
    float x = 0, y = 0, z = 0, r = 0;
    int n = 0;
    const auto near1 = [&](const At& a) { return std::hypot(a.x - s.at[0].x, a.y - s.at[0].y) < 1.2f; };
    for (int i = 0; i < s.count; i++)
        if (near1(s.at[i])) x += s.at[i].x, y += s.at[i].y, z += s.at[i].z, n++;
    if (!n) return {};
    x /= n, y /= n;
    const bool inside = z / n < .3f;
    z = z / n + .35f;  // a little above the grip
    for (int i = 0; i < s.count; i++)
        if (near1(s.at[i])) r = std::fmax(r, std::hypot(s.at[i].x - x, s.at[i].y - y));
    const float flat = std::fmax(std::hypot(x, y), .01f);
    sight::Focus f{static_cast<int16_t>(x * 100), static_cast<int16_t>(y * 100), static_cast<int16_t>(z * 100), static_cast<uint8_t>((r + .8f) * 10), 0};
    for (int v = 0; v < sight::kViews; v++) {
        const float t = sight::kCameras[v].turn * sight::kDegree, side = (-std::sin(t) * (inside ? -x : x) + std::cos(t) * y) / flat;
        f.seen |= static_cast<uint64_t>(std::lround(7 + 5 * side + (sight::kCameras[v].up > 30 ? 0 : 3))) << (4 * v);
    }
    return f;
}

}  // namespace rods
