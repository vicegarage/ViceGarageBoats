// The boat shops: where they are, when their menu opens and what they ask. No game calls here.
#pragma once
#include <cmath>
#include <cstdint>

namespace shops {

struct Shop {
    const char* name;
    float x, y, heading;  // where the boat lies: degrees, 0 north, turning left
    float cams[3];        // where the cameras stand: degrees from the bow, turning left
};
// Measured in the game with a boat of 9 m in each.
inline constexpr Shop kAll[] = {
    {"Boat 'n' Spray - Lift", -6347, -6285, 290, {35, -35, 150}},
    {"Boat 'n' Spray - Slipway", 738, -1746, 0, {35, -35, 150}},
    {"Boat 'n' Spray - North Slipway", -1155, 7663, 330, {35, -35, 150}},
    {"Boat 'n' Spray - Piers", -6637, 3056, 45, {35, -35, 150}},
};
inline constexpr int kCount = sizeof(kAll) / sizeof(kAll[0]);
constexpr float kRadius = 9, kSpeed = 2.5f, kGone = 25;  // m, m/s, m

// The shop whose menu opens now, or -1. Once it has been open, or could not open, the boat has to leave before it opens again.
class Gate {
public:
    int ask(float x, float y, float speed) {
        int at = 0;
        float d = 1e9f;
        for (int i = 0; i < kCount; i++)
            if (const float m = std::hypot(kAll[i].x - x, kAll[i].y - y); m < d) d = m, at = i;
        if (d > kGone) shut_ = false;
        if (shut_ || d > kRadius || !(speed <= kSpeed)) return -1;
        shut_ = true;
        return at;
    }
    void shut() { shut_ = true; }
    void open() { shut_ = false; }
private:
    bool shut_ = false;
};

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
