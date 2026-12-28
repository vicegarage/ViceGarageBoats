// The game's records of how the registered vehicles look. Script only.
#pragma once
#include <cstdint>

#include "look_file.h"

namespace looks {
// Finds what it needs in the game, once, from the mod's own thread. Without it looks can be neither read nor made, and the rest of the mod goes on.
void start(const uint8_t* image);
bool ready();
uint8_t* pool(uint8_t* gameBase);  // for owned::exists; null: not found
bool read(uint8_t* gameBase, uint32_t key, Look& out);
// The key of a record that looks like that. With the wanted key when that is free or has that look already; else a new record with a key of its own. 0: it can't be made.
uint32_t make(uint8_t* gameBase, const Look&, uint32_t wantedKey);
}  // namespace looks
