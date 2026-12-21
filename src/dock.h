// Registering a boat, which the boat shops do (shop.h), and the berths in the player's marinas.
#pragma once
#include <cstdint>

#include "boats.h"
#include "game_calls.h"
#include "marinas.h"

namespace dock {
// Takes the fee and gives the boat a berth. Takes some frames. Never makes it the vehicle in use.
bool enroll(uint8_t* gameBase, const calls::Handle& boat, uint32_t inventory, const bool (&owned)[marinas::kCount]);
void berthLeftOver(uint8_t* gameBase, uint32_t inventory, const bool (&owned)[marinas::kCount]);  // from the script, a few times a second
void keepCar(uint8_t* gameBase, uint32_t inventory, const bool (&owned)[marinas::kCount]);  // from the script, a few times a second
void oneOfEach(const calls::Handle& in);  // in: what the player sits in
void out(uint32_t look);  // that boat is the one that is out now: ordered
void sendBack(const calls::Handle& ped, const bool (&owned)[marinas::kCount]);  // from the script, a few times a second: only one is out, the others go back to their berths
void takeAway(const calls::Handle& boat);  // out of the world: DELETE_VEHICLE does nothing to those VISE has made
struct Room { int free = 0, all = 0; };
Room room(uint8_t* gameBase, const bool (&owned)[marinas::kCount], sizes::Size size);  // the berths in the player's marinas a boat of that size may have
void keepFree(const calls::Handle& ped, const bool (&owned)[marinas::kCount]);  // from the script, a few times a second: the game's own boats out of the player's berths
void saveLoaded();
const boats::Kind* kindOf(const calls::Handle& vehicle);  // null: no boat or jet ski
bool isBoat(const calls::Handle& vehicle);
bool isMine(const calls::Handle& vehicle);  // a registered one
}  // namespace dock
