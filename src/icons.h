// The marinas' icons on the minimap and the map.
#pragma once
#include <cstdint>
#include "sale.h"

namespace icons {
// Makes the marina's icon what it should be. For the script, now and then: the game drops icons when a save is loaded.
void keep(int marina, sale::Icon icon);
// The place the map shows now (as it last said), or 0.
uint32_t focus();
// The boat shops' icons (anchors): makes again any the game dropped. Every frame from the script; looks once a second.
void keepShops();
// The game's questions about our places' icons and positions get an answer. Null when it is in, otherwise why not.
const char* answer();
// Puts the marinas among the places the map can go to ("View on map"). After answer.
const char* onMap();
}  // namespace icons
