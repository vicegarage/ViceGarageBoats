// The cars' count at the Pay 'n' Spray ("6/14 Stored vehicles") leaves the boats out.
#pragma once
#include <cstdint>

namespace counted {
// Finds its place in the game's code, by the mod's own thread, and hooks it. Null, or why not: then boats go on taking spaces of that count, and nothing else changes.
const char* start(const uint8_t* image);
}  // namespace counted
