// What the game's realty app needs to sell a marina: a price, texts, and the mark that it is for sale in this save.
#pragma once
#include <cstdint>

namespace listing {

// The garage on sale whose price and texts ours are copied from, and its place.
constexpr uint32_t kLikeItem = 0x3CE76600, kLikePlace = 0x0F5C8469;

// Puts the rows of all marinas in, again if the game has read its tables anew. True when they are in. Cheap when nothing changed.
bool add(uint8_t* gameBase);
bool setPrice(int marina, uint32_t dollars);
// What the game asks for a boat. False: it has no price.
bool price(uint32_t item, uint32_t& dollars);
bool setPriceOf(uint32_t item, uint32_t dollars);
// What the game's shops pay for one: registered to the player, or not theirs. False: they do not buy it.
bool sale(uint32_t item, bool registered, uint32_t& dollars);
// The game's own price, also in a test build, where setPriceOf has made every boat a dollar: what the shop pays and asks for repairs goes by it.
bool ownPrice(uint32_t item, uint32_t& dollars);

// -1: the game doesn't know the marina (yet). 0: not for sale in this save. 1: for sale, or bought.
int unlocked(int marina);
bool addFlag(int marina);  // where unlocked() says -1
void unlock(int marina);

}  // namespace listing
