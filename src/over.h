// A hook in front of a game function, also of one that another mod of the family has hooked first.
#pragma once
#include "host.h"
#include "rows.h"

namespace over {
// The first byte of a hooked function is a jump. Ours can go in front of the hooks VISE put there, not of anything else.
inline bool free(uint32_t at) {
    uint8_t b = 0;
    return rows::copy(&b, host::gameBase() + at, 1) && (b != 0xE9 || host::linkable(at));
}
template <class F> const char* hook(uint32_t at, F* ours, F** was) {
    return free(at) ? host::hook(at, reinterpret_cast<void*>(ours), reinterpret_cast<void**>(was)) : "another mod changed the same game code";
}
}  // namespace over
