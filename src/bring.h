// Bringing an ordered boat: a woman in a bikini drives it to the player from where the player does not look, jumps off it into the water and
// swims away. Boat Hoes (hoes.h) orders it.
#pragma once
#include <cstdint>

#include "game_calls.h"

namespace bring {
// dollars: what it costs. False, and the player is told why, when it can't come.
bool order(uint8_t* gameBase, const calls::Handle& ped, uint64_t model, uint32_t look, uint32_t dollars);
const char* refusal(uint8_t* gameBase, const calls::Handle& ped, uint64_t model, uint32_t look, uint32_t dollars);  // why this boat can't come now; empty when it can
bool byRoad();  // of the last one asked about that can come: on a trailer behind a truck (haul.h), as there is no water near
bool busy();
void frame(const calls::Handle& ped);  // every frame from the script
void forget();  // another save: what was there is gone
void stop();    // the mod goes: takes her away
}  // namespace bring
