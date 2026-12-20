// Fuel for boats: when one is filled up at a pump, and what that costs. No game calls here. The game itself uses a boat's fuel up.
#pragma once
#include <cstdint>

namespace fuel {

constexpr float kReach = 20, kSpeed = 2.5f;  // m from a pump to the middle of the boat, m/s: as good as lying still. Some pumps stand 19 m from the water
constexpr float kFull = 0.95f;               // from there on there is nothing to fill up
constexpr float kLow = 0.2f;                 // the player is told
constexpr uint32_t kFillMs = 8000;           // from empty to full
constexpr float kDollars = 1;                // for one unit of the game's: a big boat holds 450, a jet ski much less

// The nearest pump to x, y. -1: none within that many metres.
int nearest(float x, float y, float within);

uint32_t price(float units);  // whole dollars, rounded up; 0 only for nothing

// Filling one boat up. It is paid for at the end: for what went in, and never for more than the player has.
class Filling {
public:
    bool start(uint64_t nowMs, float tank, float level, uint64_t dollars);  // false: full already, or not a dollar to spend
    float level(uint64_t nowMs) const;  // what is in the tank by then
    bool done(uint64_t nowMs) const { return level(nowMs) >= to_; }
    uint32_t owed(uint64_t nowMs) const { return price(level(nowMs) - from_); }
    bool short_of() const { return to_ < tank_; }  // the money does not last for a full tank
    float from() const { return from_; }
    float bought(uint32_t dollars) const { return from_ + dollars / kDollars; }  // what is in the tank for that much
private:
    uint64_t since_ = 0;
    float tank_ = 0, from_ = 0, to_ = 0;
};

}  // namespace fuel
