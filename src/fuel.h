// Fuel for boats: filling up at the pumps on the game's docks.
#pragma once
#include <cstdint>

#include "game_calls.h"

namespace fuel {
// From the script, a few times a second.
void look(uint8_t* gameBase, const calls::Handle& ped, const calls::Vec& at, bool inShop);
void saveLoaded();
}  // namespace fuel
