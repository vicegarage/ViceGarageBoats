// The player's marinas: kept in the game's tables, sold, shown on the map, and their boats put out when the player comes.
#pragma once

namespace marina {
const char* supported();  // null when it is, otherwise why not
bool start();   // the thread that puts our rows in
void stop();
void script();  // does not return
}  // namespace marina
