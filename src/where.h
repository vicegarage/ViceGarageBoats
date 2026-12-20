// Where the game's functions and data are, looked for once at the start (find.h).
#pragma once
#include <cstdint>

#include "prints.h"

namespace where {
const char* look(const uint8_t* image);  // null when all were found, otherwise why not. Then the mod has to stay off
uint32_t rva(Place);                     // from the start of the game's image
}  // namespace where
