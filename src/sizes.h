// Small, medium and big: of a boat, and of a berth. A boat lies in a berth of its size or of a bigger one, never in a smaller one.
#pragma once
#include <cmath>
#include <cstdint>

namespace sizes {

enum class Size : uint8_t { small, medium, big, none };  // none: too big for any berth, or not a boat that is kept
constexpr int kCount = 3;

// What fits: measured with a boat of each size docked in the game (Squalo, Torlan, Dibnah), and up to 0.7 m more where the next one is hardly bigger.
// Big takes the two large yachts as well, the Yakuruna (28.0 x 7.7) and the Calder (21.0 x 8.7); not the trawler Cretacean (24.9 x 9.0), nor the barge
// and the container ship (the user, 2026-12-24).
struct Limit { float length, width; };
inline constexpr Limit kMost[kCount] = {{9.9f, 3.7f}, {16.6f, 5.2f}, {28.2f, 8.8f}};
constexpr Size of(float length, float width) {
    if (length <= 0) return Size::none;
    for (int s = 0; s < kCount; s++)
        if (length <= kMost[s].length && width <= kMost[s].width) return static_cast<Size>(s);
    return Size::none;
}

// The slots of the game's list each size has. The number of a slot tells its size, so the game itself keeps a big boat out of a small berth.
inline constexpr int kFirst[kCount + 1] = {0, 8, 12, 15};
constexpr int roomFor(Size s) { return s == Size::none ? 0 : kFirst[static_cast<int>(s) + 1] - kFirst[static_cast<int>(s)]; }
constexpr Size ofSlot(int slot) { return slot < kFirst[1] ? Size::small : slot < kFirst[2] ? Size::medium : slot < kFirst[3] ? Size::big : Size::none; }

// Whether something dx, dy from the middle of a berth of that size is in it, or so near that a boat there would touch it. heading: radians
inline bool covers(Size s, float heading, float dx, float dy) {
    if (s == Size::none) return false;
    const Limit& m = kMost[static_cast<int>(s)];
    return std::fabs(dy * std::cos(heading) - dx * std::sin(heading)) < m.length / 2 + 4 && std::fabs(dx * std::cos(heading) + dy * std::sin(heading)) < m.width / 2 + 1.5f;
}

}  // namespace sizes
