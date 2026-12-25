// Giving the player one of the game's awards, and moving a vehicle to another space. Script fiber only; both take some frames.
#pragma once
#include <cstdint>

#include "owned.h"

namespace gifts {
bool ready();  // looks for what the requests need the first time
bool give(uint32_t award, bool (*there)(void*), void* self);  // there: whether it has arrived
template <class F> bool give(uint32_t award, F there) { return give(award, [](void* f) { return (*static_cast<F*>(f))(); }, &there); }

// Buys one such item into that slot of the parent item: the game takes the item's price (dollars) from the player by itself. False when the game refuses,
// as without enough money; nothing has changed then.
bool buy(uint32_t inventory, const owned::Money&, uint32_t item, uint32_t dollars, uint32_t parentLo, uint32_t parentHi, uint32_t slot);

// Takes that many dollars from the player. False when the game refuses.
bool spend(uint32_t inventory, const owned::Money&, uint32_t dollars);

// Takes the vehicle's item out of the game's records for good, as the game's shop does when it buys one, but pays nothing. Pay: cash to the player.
bool remove(uint32_t inventory, const owned::Vehicle& v);
bool pay(uint32_t inventory, uint32_t dollars);

// The vehicle's item into that slot of the parent item. False when the game refuses.
bool move(uint32_t inventory, uint32_t itemLo, uint32_t itemHi, uint32_t parentLo, uint32_t parentHi, uint32_t slot);
}  // namespace gifts
