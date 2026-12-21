// The rules for boats: which place a vehicle may go to, when the delivery app must refuse, and where on the water a boat is put. No game calls here.
#pragma once
#include <cstdint>

namespace boats {

// Boats are kept in marinas and nowhere else, and nothing else is kept there.
constexpr bool mayStand(bool boat, bool marina) { return boat == marina; }

// An order takes one vehicle out and puts the one in use away. Two of a kind can change places; otherwise the one in use needs a free space
// of its own kind.
enum class Refuse { no, water, view, berth, space };  // water: none near the player. view: only where the player looks. berth / space: none free for the boat / car in use
struct Order {
    bool boat = false;      // what is ordered
    bool water = false;     // water for it near the player, out of sight
    bool inSight = false;   // or only where the player looks
    bool inUse = false;     // there is a vehicle in use, and whether that is a boat
    bool boatInUse = false;
    bool berth = false, space = false;  // a free one in the player's marinas, in the car garages
};
Refuse refuse(const Order&);

// The camera: where it is, its yaw and pitch as the game has them (radians; yaw 0 north, turning left), half the picture's width,
// and how far it is above the water.
struct Eye { float x = 0, y = 0, yaw = 0, pitch = 0, half = 0, above = 0; };
bool inView(const Eye&, float x, float y, float radius);  // whether something of that size there may be in the picture, walls or not
float halfWidth(float fov);  // from the game's field of view (upright, degrees or radians), for the widest screens and some more

// The way a boat is brought to a player at x, y: from a place on the water where the player does not look, through open water only, to the nearest
// place to them that has room for it. Searched from the player outwards over squares of water, so where the boat is made there is always a way.
constexpr float kNearest = 14, kHidden = 70, kFurthest = 160;  // m from the player to where it is made, on top of half the boat's length
constexpr float kReach = 75;                                    // m from the player to where it stops, at most
struct Spot { bool found = false; float x = 0, y = 0, heading = 0; bool inSight = false; };  // radians, bow along the way. inSight: not found, but in sight there is one
struct Point { float x = 0, y = 0; };
struct Way { static constexpr int kMost = 40; Spot spot; bool alongside = false; int count = 0; Point at[kMost]; };  // where to steer to, one after the other; the last is where it stops
using At = bool (*)(void* self, float x, float y);
// The game says water for land as well where the sea would be under it, so isWater alone won't do: isSolid is asked too, and only for squares
// the search comes to, as it takes the game longer. width: the boat comes alongside, as near to the player as its outline fits, by wide bends and a straight run-in;
// 0: only up to where it could turn round, which is asked quicker. from: the boat is there already, and only the way is asked for.
Way wayOverWater(float x, float y, float length, At isWater, At isSolid, At seen, void* self, const Spot* from = nullptr, float width = 0);
// On the last stretch, from a to its lying place `to`: whether the boat is there. Level with it or past it, or come to rest near it: never sent back
// for the last metres, which a long boat can only make by going to and fro.
bool arrived(const Point& a, const Point& to, float x, float y, float speed, float length);

// The game's table of which items are unlocked: rows of 16 bytes {key, unused, where the flag is}, room a power of two, each key at its own
// place or the next free one after it. Where the key is, or where it would go; -1 when the table is nothing like that or too full to add to.
struct FlagRow { int at = -1; bool there = false; };
FlagRow flagRow(const uint8_t* rows, uint32_t room, uint32_t count, uint32_t key);

}  // namespace boats
