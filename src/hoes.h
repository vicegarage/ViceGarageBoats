// Boat Hoes: the phone's app for the player's boats, beside the game's own delivery app for cars. The app itself is a script (hoes.luau) that
// this puts into VISE's scripts folder; what is ordered in it is brought by bring.h.
#pragma once
#include <cstdint>

#include "game_calls.h"

namespace hoes {
void start();  // the script and the events
void stop();   // takes both away
void saveLoaded();
void frame(uint8_t* gameBase, const calls::Handle& ped);  // every frame from the script
}  // namespace hoes
