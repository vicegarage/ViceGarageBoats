// Boat Hoes: the phone's app for the player's boats. Its tile (hoes.luau) opens the page of the game's own delivery app, which lists the
// player's boats and nothing else then (hooks.cpp). What is ordered there the game never hears of: this brings it.
#pragma once
#include <cstdint>

#include "game_calls.h"

namespace hoes {
void start();  // the script and the events
void stop();   // takes both away
void saveLoaded();
bool on();                     // the page now open is Boat Hoes'. From any thread
void ordered(uint64_t model, bool credit);  // the player has pressed Request on that boat's page; credit: it said it costs one, not money
void frame(uint8_t* gameBase, const calls::Handle& ped);  // every frame from the script
}  // namespace hoes
