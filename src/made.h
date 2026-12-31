// A registered boat made the way the game's own delivery makes a car: out of its saved setup, so it has exactly its paint and parts.
// A boat made from the model and dressed afterwards keeps what the model gave it at random (a bimini, other paint: seen 2026-12-21).
#pragma once
#include <cstdint>

#include "game_calls.h"

namespace made {

// Starts making the boat with that saved look at a place. False when the game cannot (no free setup, no task type); then nothing is held.
bool start(uint32_t look, const calls::Vec& at, float heading);
// The same for any vehicle, from its loaded model. It is this script's own, so it can be deleted: those VISE makes belong to nobody and never go (22 trucks drove around the
// map after 22 deliveries, seen 2026-12-25).
bool startModel(uint64_t model, const calls::Vec& at, float heading);
// Each frame after start: 0 still being made, 1 made (out is the boat, with its look on), -1 the game refused it.
int poll(calls::Handle& out);
bool busy();
// Whoever began it no longer wants it (another save, too slow): it is finished without them and then taken away. Until that is done busy() says yes.
void letGo(void (*away)(const calls::Handle&));

}  // namespace made
