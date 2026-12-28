// Made by a script from the game: do not edit. Each print is the size, the length looked at and the checksum of one function of the game (find.h says how); each place is
// such a function, or what the number at "at" inside it points to. No address of the game is written down anywhere.
#pragma once
#include "find.h"

namespace tag_where {
enum Place { kHasTag, kForgetLook, kPlaces };
constexpr uint32_t kImageSize = 0xB06D000;  // of the game these were made from
constexpr find::Print kPrints[] = {
    {0x59, 0x59, 0x1DF88B7227594CCCull},
    {0x48, 0x48, 0x634FB3CB1FE491B3ull},
};
constexpr find::From kFrom[kPlaces] = {
    {0, 0x0},  // HasTag
    {1, 0x0},  // ForgetLook
};
constexpr int kPrintCount = sizeof(kPrints) / sizeof(kPrints[0]);
}  // namespace tag_where
