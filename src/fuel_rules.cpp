#include "fuel_rules.h"

#include <algorithm>
#include <cmath>

#include "pumps.h"

namespace fuel {

int nearest(float x, float y, float within) {
    int at = -1;
    float least = within;
    for (int i = 0; i < pumps::kCount; i++)
        if (const float d = std::hypot(pumps::kAll[i].x - x, pumps::kAll[i].y - y); d <= least) least = d, at = i;
    return at;
}

uint32_t price(float units) { return units > 0 ? static_cast<uint32_t>(std::ceil(units * kDollars)) : 0; }

bool Filling::start(uint64_t nowMs, float tank, float level, uint64_t dollars) {
    if (!(tank > 0) || !(level >= 0) || level >= tank * kFull || !dollars) return false;
    since_ = nowMs, tank_ = tank, from_ = level;
    const double most = static_cast<double>(dollars) / kDollars;
    to_ = most < tank - level ? level + static_cast<float>(most) : tank;
    return true;
}

float Filling::level(uint64_t nowMs) const {
    const double share = nowMs > since_ ? static_cast<double>(nowMs - since_) / kFillMs : 0;
    return static_cast<float>(std::min<double>(to_, from_ + tank_ * share));
}

}  // namespace fuel
