// The marinas, their berths and the boats in the game's own tables.
#pragma once
#include <windows.h>

#include <cstdint>

namespace tables {

// From the mod's own thread, again and again: the game reads its tables anew at times. True when all of ours is in.
bool keep(uint8_t* gameBase, bool afterViceGarage = false);  // afterViceGarage: only the tables that have ViceGarage's rows already
void makeSure();  // all in right now, on the game's thread that is about to read a save
bool has(uint8_t* gameBase, uint32_t item);  // whether that item is in the tables, as ViceGarage's are once it has started
bool loaded(uint8_t* gameBase);  // whether the game has read its tables
const char* whyNot();  // what keeps ours out, for the log
// The table of places belongs to the game, which frees it: ours are in it only from its reading to its freeing.
void keepPlaces();  // from the script: puts them in again when another mod that stopped took them out
void freePlaces();  // the game frees its places now
void addPlaces();
void takePlacesOut();
void withParq();  // Parq is installed: before anything else here
bool placesIn();
// A marina's berths as the game writes down the spots of a garage, 0x40 bytes each, for the map's words about it. They are in no table: the
// game counts no spots in a marina. Null before the table of places was read.
const void* berthPoints(int marina);

}  // namespace tables
