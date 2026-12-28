// Finds the game's functions and data by what the code looks like, so that no address is written down anywhere in the mod.
// The game's image has a list of all its functions with their sizes. A print is the size of one and a checksum of its code: from byte 16 on,
// as other mods' hooks sit before that, and with the numbers that point elsewhere (calls, jumps, data) as zeros.
#pragma once
#include <cstdint>

namespace find {
constexpr int kMostPrints = 128;
struct Print { uint32_t size, upTo; uint64_t sum; };  // upTo: how much of it counts. Launchers put code of their own into some functions
struct From { int print; uint32_t at; };  // at 0: the function itself; otherwise what the number there in its code points to

constexpr uint32_t kSkip = 16;

// The image as it is in memory. out gets the places, as distances from its start. False when any print fits no function or more than one, or
// a place is outside the image: bad is the print then, -1 when the image is not as expected, -2 for a place.
// dataEnd: the size of the image the prints were made from (0: this one's). A launcher may add to the image, and what looks like a pointer to
// data must be judged the same all the same.
bool all(const uint8_t* image, const Print* prints, int printCount, const From* from, int places, uint32_t* out, int& bad, uint32_t dataEnd = 0);
}  // namespace find
