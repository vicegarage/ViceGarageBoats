// Whether one of the game's sorted tables has ViceGarage's rows already. Then it was complete when ViceGarage looked, and ours need not wait again:
// soon after, the game makes other things from these tables, which would lack ours.
#pragma once
#include "rows.h"

namespace vouched {
inline bool byViceGarage(const uint8_t* list, int count, uint32_t stride) {
    constexpr uint32_t kFrom = 0x7647A500, kTo = 0x7647A5FF;
    int lo = 0, hi = count;
    uint32_t key = 0;
    while (lo < hi) {
        const int mid = (lo + hi) / 2;
        if (!rows::copy(&key, list + size_t(mid) * stride, 4)) return false;
        if (key < kFrom) lo = mid + 1;
        else hi = mid;
    }
    return lo < count && rows::copy(&key, list + size_t(lo) * stride, 4) && key >= kFrom && key <= kTo;
}
}  // namespace vouched
