// Boats and marinas that a save lost come back (B-085). The list of what the player has lies in each story save, how the boats look in a file beside the plugin; after a
// load the two are compared with what the game has, and what is missing is offered in the app's Boats tab. Nothing comes back without the player's yes.
#pragma once
#include <cstdint>

#include "game_calls.h"
#include "marinas.h"

namespace lost_boats {
void start(const uint8_t* image);  // at the mod's start: asks VISE for the save's data
void disk();                       // from the mod's own thread, again and again: reads and writes the file
void saveLoaded();
unsigned lostPlaces();  // that the save's list has and the game has not, a bit each; 0 until that is known
void changed();  // a boat was sold: off the list at once, before a save is made
// From the script, only when it is certain what the player owns.
void frame(uint8_t* gameBase, const calls::Handle& ped, const bool (&owned)[marinas::kCount], int home, bool (*owns)(int marina));
}  // namespace lost_boats
