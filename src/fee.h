// What was paid for a delivery on its way: paid back when the boat goes back to its marina without having been brought (B-125). Once, and never after it was brought.
#pragma once
#include <cstdint>

namespace fee {
class Fee {
    uint32_t held_ = 0;
public:
    void paid(uint32_t dollars) { held_ = dollars; }
    void brought() { held_ = 0; }
    uint32_t back() {  // the dollars to give back now; 0: none
        const uint32_t d = held_;
        held_ = 0;
        return d;
    }
};
}  // namespace fee
