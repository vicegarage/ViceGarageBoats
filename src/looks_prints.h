// Made by a script from the game: do not edit. Each print is the size, the length looked at and the checksum of one function of the game (find.h says how); each place is
// such a function, or what the number at "at" inside it points to. No address of the game is written down anywhere.
#pragma once
#include "find.h"

namespace looks_where {
enum Place { kLookList, kNewLook, kEmptyLook, kListMemory, kMoreLooks, kVehiclePool, kPlaces };
constexpr uint32_t kImageSize = 0xB06D000;  // of the game these were made from
constexpr find::Print kPrints[] = {
    {0x2B8, 0x2B8, 0xC793A0085D4539B3ull},
    {0x7F1, 0x7F1, 0x6B35574E78598DDEull},
    {0x67, 0x67, 0xC465DF74CC8D1763ull},
    {0x6A8, 0x6A8, 0x44EB16391E4DA1A6ull},
    {0xE2, 0xE2, 0x1C62DCEE800CA96Dull},
    {0x522, 0x522, 0x5B2C282DA6CC9669ull},
};
constexpr find::From kFrom[kPlaces] = {
    {0, 0x4F},  // LookList
    {1, 0x797},  // NewLook
    {2, 0x0},  // EmptyLook
    {3, 0x119},  // ListMemory
    {4, 0xB8},  // MoreLooks
    {5, 0x323},  // VehiclePool
};
constexpr int kPrintCount = sizeof(kPrints) / sizeof(kPrints[0]);
}  // namespace looks_where
