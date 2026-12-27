// The boat shops: the player drives a boat in, as into a pay and spray, and gets the same menu for it. The menu itself is a script
// (shop.luau) that this puts into VISE's scripts folder.
#pragma once
#include <cstdint>

#include "game_calls.h"
#include "marinas.h"

namespace shop {
void start();  // the script and the events
void stop();   // takes both away
void saveLoaded();
void home(int reached);  // the furthest home the player owns (sale.h)
calls::Handle boat();  // the one in a shop now, nothing when none is
// Every frame from the script. Waits inside while a boat is registered.
void frame(uint8_t* gameBase, const calls::Handle& ped, const bool (&owned)[marinas::kCount]);
}  // namespace shop
