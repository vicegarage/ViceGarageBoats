// Pixels: a stored picture made whole. Points are red, green, blue, alpha, rows from the top.
#pragma once
#include <cstdint>

namespace paint {
// The format graphics cards know as BC1: 8 bytes for 4 x 4 points. w and h are multiples of 4.
void unpack(const uint8_t* stored, int w, int h, uint8_t* points);
}  // namespace paint
