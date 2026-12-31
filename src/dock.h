// Registering a boat, which the boat shops do (shop.h), and the berths in the player's marinas.
#pragma once
#include <cstdint>

#include "boats.h"
#include "game_calls.h"
#include "marinas.h"

namespace dock {
// Takes the fee and gives the boat a berth. Takes some frames. Never makes it the vehicle in use.
bool enroll(uint8_t* gameBase, const calls::Handle& boat, uint32_t inventory, const bool (&owned)[marinas::kCount]);
// A boat that a save lost, into that berth, for free: with its old number, and a look that is there already. Never the vehicle in use. False: the game refused, or it is there.
bool bringBack(uint8_t* gameBase, uint32_t inventory, const boats::Kind&, uint32_t number, uint32_t look, int marina, int slot);
void late(uint8_t* gameBase);  // from the script, a few times a second: a boat paid for whose record had not come in time
void berthLeftOver(uint8_t* gameBase, uint32_t inventory, const bool (&owned)[marinas::kCount]);  // from the script, a few times a second
void leaving(const calls::Handle& ped);  // right before the game hears that the player leaves a marina
void left();  // every frame
void keepCar(uint8_t* gameBase, uint32_t inventory, const bool (&owned)[marinas::kCount]);  // from the script, a few times a second
void knowAgain(const calls::Handle& ped);  // the game makes the boat that is out once more when the character is switched
void oneOfEach(const calls::Handle& ped);
uint32_t outLook();  // the look of the boat that is out, 0: none
void out(uint32_t look);  // that boat is the one that is out now: ordered
void sendBack(const calls::Handle& ped, const bool (&owned)[marinas::kCount], const calls::Handle& inShop);  // from the script, a few times a second: only one is out, the others go back to their berths
void pulseIcon();  // the boat is made for a delivery: the icon pulses for a while and shows from afar, as a delivered car's does
void keepIcon();  // every frame: the boat that is out has the icon the game gives the vehicle in use
void takeAway(const calls::Handle& boat);  // out of the world: DELETE_VEHICLE does nothing to those VISE has made
struct Room { int free = 0, all = 0; };
Room room(uint8_t* gameBase, const bool (&owned)[marinas::kCount], sizes::Size size);  // the berths in the player's marinas a boat of that size may have
int freeIn(uint8_t* gameBase, int marina);  // the free berths in one of the player's marinas; -1: not known
void keepFree(const calls::Handle& ped, const bool (&owned)[marinas::kCount]);  // from the script, a few times a second: the game's own boats out of the player's berths
void saveLoaded();
void recallOut();  // the boat that was out before a hot reload
const boats::Kind* kindOf(const calls::Handle& vehicle);  // null: no boat or jet ski
const boats::Kind* sameModel(const boats::Kind& kind);     // the game's other item for the same model; null: there is one only
bool isBoat(const calls::Handle& vehicle);
bool isMine(const calls::Handle& vehicle);  // a registered one
void giveOwner(const calls::Handle& ped, const calls::Handle& vehicle);  // it is that person's property
void giveOwner(const calls::Handle& ped);  // from the script, a few times a second: the registered boats in the world are that person's property
}  // namespace dock
