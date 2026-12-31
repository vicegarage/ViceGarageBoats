// What the shop's menu asked for and the plugin has not done yet. Used under a lock (shop.cpp).
#pragma once
#include "shop_wire.h"

namespace shop {
class Todo {
    static constexpr int kMost = 8;
    wire::Do all_[kMost];
    int n_ = 0;
    bool atWork_ = false;
    uint64_t quiet_ = 0;
    void dropRows() {
        int n = 0;
        for (int i = 0; i < n_; i++)
            if (all_[i].what != wire::What::row) all_[n++] = all_[i];
        n_ = n;
    }
public:
    // Something was bought or taken off: a press right after it is the second half of a double press. A part just taken off was bought again by it.
    void changed(uint64_t ms) { quiet_ = ms + 400; }
    void add(const wire::Do& d, uint64_t ms = ~0ull) {  // ms: now
        if (d.what == wire::What::none || (d.what == wire::What::row && (atWork_ || ms < quiet_)) || n_ == kMost) return;
        all_[n_++] = d;
    }
    wire::Do next() {
        if (!n_) return {};
        const wire::Do d = all_[0];
        for (int i = 1; i < n_; i++) all_[i - 1] = all_[i];
        n_--;
        return d;
    }
    // While a row is carried out, which takes many frames when it is tried on and paid, another press on one doesn't count: on deck gear the second one
    // took off what the first had just bought.
    void atWork(bool on) { atWork_ = on, dropRows(); }
    void forget() { n_ = 0; }
};
}  // namespace shop
