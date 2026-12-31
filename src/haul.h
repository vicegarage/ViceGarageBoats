// Bringing an ordered boat by road, for who is not near water: a woman of Boat Hoes drives a pickup up the road with the boat on its trailer, stops at a
// clear spot, waits until the player has walked up to her, says hello, lets the trailer go and drives off. Boat Hoes orders it through bring.h.
#pragma once
#include <cstdint>

#include "game_calls.h"

namespace haul {
bool fits(uint64_t model);  // the game has a trailer that boat is hitched to
const char* refusal(const calls::Handle& ped, uint64_t model);  // why it can't come by road now; empty when it can. Asked for each boat in the list
bool order(const calls::Handle& ped, uint64_t model, uint32_t look);  // not paid for yet when this says no
bool busy();   // until she drives off
bool waiting();  // the player went far away: nothing of it is there, and it comes when they stop near a road. Another order may take its place
enum class Result { none, brought, back };  // back: the boat is at its marina again
Result result();  // of the delivery that has just ended, or was let go beside the player; told once
void frame(const calls::Handle& ped);
void cancel();  // right after order, or while it waits: nothing is there
void forget();  // another save: what was there is gone
void stop();    // the mod goes: takes her and the truck away
}  // namespace haul
