// The list of the player's own vehicles that are in the world: a ring, the next one written over the oldest.
#pragma once
#include <cstdint>

namespace made_ring {

constexpr uint32_t kSize = 64, kTidyAt = 48;

// Takes out the ones that are gone, so that the ring never comes round to one that is still there: after 64 others the player's own counted as stolen.
// The order stays, the oldest first. Row: a, b, look. alive: whether that vehicle is in the world.
template <class Row, class Alive> void tidy(Row (&rows)[kSize], uint32_t& next, Alive alive) {
    Row left[kSize] = {};
    uint32_t n = 0;
    for (uint32_t i = 0; i < kSize; i++)
        if (const Row& r = rows[(next + i) % kSize]; (r.a || r.b) && alive(r.a, r.b)) left[n++] = r;
    for (uint32_t i = 0; i < kSize; i++) rows[i] = left[i];
    next = n;  // all 64 there: the oldest is the next to go, as before
}

}  // namespace made_ring
