// The rules for boats: which place a vehicle may go to, when the delivery app must refuse, and where on the water a boat is put. No game calls here.
#pragma once
#include <cstdint>

namespace boats {

// Boats are kept in marinas and nowhere else, and nothing else is kept there.
constexpr bool mayStand(bool boat, bool marina) { return boat == marina; }

// An order takes one vehicle out and puts the one in use away. Two of a kind can change places; otherwise the one in use needs a free space
// of its own kind.
enum class Refuse { no, water, berth, space };  // water: none near the player. berth / space: none free for the boat / car in use
struct Order {
    bool boat = false;      // what is ordered
    bool water = false;     // water for it near the player
    bool inUse = false;     // there is a vehicle in use, and whether that is a boat
    bool boatInUse = false;
    bool berth = false, space = false;  // a free one in the player's marinas, in the car garages
};
Refuse refuse(const Order&);

// At a dock: whether the boat the player is in gets registered, or what is in the way.
enum class Dock { yes, wait, notBoat, kind, mine, marina, berth, room };
struct AtDock {
    float metres = 1e9f, speed = 0;  // from the middle of the dock; m/s
    bool boat = false, keeps = false, mine = false;  // what the player is in: a boat, one that may be kept, registered already
    int marinas = 0, berths = 0;                     // owned ones, and free berths in those
    bool inUse = false, boatInUse = false;           // there is a vehicle in use, and whether that is a boat: it has to go somewhere first
    int loose = 0;                                   // cars without a garage
};
constexpr float kDockRadius = 9, kDockSpeed = 2.5f;
constexpr int kLoose = 20;  // what the game has room for
Dock atDock(const AtDock&);

// The nearest place on the water for a boat of that length, for a player at x, y: water all around it, and not on top of the player.
constexpr float kNearest = 14, kFurthest = 120;  // m from the player, on top of half the boat's length
struct Spot { bool found = false; float x = 0, y = 0, heading = 0; };  // radians, its side to the player
using At = bool (*)(void* self, float x, float y);
// The game says water for land as well where the sea would be under it, so isWater alone won't do: isSolid is asked too, and only where all the
// rest is right, as it takes the game longer.
Spot onWater(float x, float y, float length, At isWater, At isSolid, void* self);

// The game's table of which items are unlocked: rows of 16 bytes {key, unused, where the flag is}, room a power of two, each key at its own
// place or the next free one after it. Where the key is, or where it would go; -1 when the table is nothing like that or too full to add to.
struct FlagRow { int at = -1; bool there = false; };
FlagRow flagRow(const uint8_t* rows, uint32_t room, uint32_t count, uint32_t key);

}  // namespace boats
