#include "sale.h"

#include <algorithm>
#include <cmath>

#include "marinas.h"

namespace sale {

int homeReached(const bool (&ownsHome)[6]) {
    for (int home = 5; home >= 2; home--)
        if (ownsHome[home]) return home;
    return 0;
}
int HomeGate::ask(uint64_t nowMs, bool playing, int home) {
    if (!playing) since_ = 0;
    else if (!since_ || home != home_) since_ = nowMs, home_ = home;
    settled_ = since_ && nowMs - since_ >= 3000;
    return settled_ ? home_ : 0;
}
bool onSale(int marina, int home) { return home >= marinas::kAll[marina].home; }
const char* whyNoMarina(int home) {
    for (int g = 0; g < marinas::kCount; g++)
        if (onSale(g, home)) return "You need a marina to register a boat";
    static_assert(marinas::kAll[0].home == 2);  // the first one
    return "Marinas go on sale with your 2nd home";
}

uint32_t otherPrice(uint32_t dollars, int way) {
    const uint32_t from = way < 0 && dollars ? dollars - 1 : dollars;  // down from a border: the steps below it
    const uint32_t step = from < 20000 ? 500 : from < 200000 ? 5000 : from < 2000000 ? 50000 : 500000;
    if (way < 0) return dollars ? from / step * step : 0;
    return std::min((dollars / step + 1) * step, kMostDollars);
}

int32_t pricePlace(uint32_t dollars) {
    int32_t below = 0, all = 0;  // the steps up to the price, and up to the most
    for (uint32_t p = 0; p < kMostDollars; p = otherPrice(p, 1), all++)
        if (p < dollars) below++;
    return (below * 10 + all / 2) / all;
}

uint32_t registerFee(uint32_t price, uint32_t percent) {
    const uint64_t fortieths = price <= 100000 ? uint64_t(price) * 10 : 1000000 + uint64_t(price);  // a quarter, and beyond $100,000 a fortieth
    const uint64_t whole = std::min<uint64_t>((fortieths + 1999) / 2000 * 50, 100000);
    return static_cast<uint32_t>(whole * percent / 100);
}

uint32_t boatFee(uint32_t price, int size, uint32_t percent) {
#ifdef VGB_EDITOR  // a test build: every boat for a dollar
    (void)price, (void)size, (void)percent;
    return 1;
#else
    const uint32_t asCar = registerFee(price, 100), least = size >= 0 && size < 3 ? kLeastFee[size] : 0;
    return static_cast<uint32_t>(uint64_t(asCar > least ? asCar : least) * percent / 100);
#endif
}

static float toBerths(int marina, float x, float y) {
    float least = 1e9f;
    for (int i = 0; i < marinas::kAll[marina].count; i++)
        least = std::min(least, std::hypot(marinas::kAll[marina].berths[i].x - x, marinas::kAll[marina].berths[i].y - y));
    return least;
}
int nearBy(float x, float y, int before) {
    if (before >= 0 && toBerths(before, x, y) < 230) return before;
    for (int m = 0; m < marinas::kCount; m++)
        if (toBerths(m, x, y) < 200) return m;
    return -1;
}

}  // namespace sale
