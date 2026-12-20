// What the plugin changes in how the game looks for a space, lists the player's vehicles for delivery, and brings one.
#pragma once
#include <cstdint>

#include "boat_rules.h"

namespace hooks {

// Null when all are in, otherwise why not. host::unhook takes them out.
bool viceGarageIn();  // ViceGarage's hook is there too, the last one it takes
bool othersIn();  // another mod has hooked where the game builds its list of properties, the last one Parq takes
const char* guard(uint8_t* gameBase);  // makes sure of the marinas before a save is read. First of all; null when it is in
const char* add(uint8_t* gameBase);
const char* bring();  // a boat that is ordered comes to the water, not to the road. Null when those are in

// What the hooks have to know, told by the mod's script.
struct Now {
    uint32_t inventory = 0;  // of the character played
    float x = 0, y = 0, z = 0;
    bool berth = false;  // a free one in the player's marinas
};
void tell(const Now&);
void ownBoats(const uint64_t* models, int count);  // the models of the registered boats
bool isOwn(uint64_t a, uint64_t b);  // whether the game made that vehicle (its handle) as one of the registered boats
int loads();  // goes up each time the game reads its places anew or frees them: another save

// Telling the game that a character came to a place or left it. Kinds: near it (the stored vehicles are put out then), on the property, at
// its spots (a stored vehicle driven away from those becomes the one in use), and in the garage itself (frozen ones are let go).
constexpr uint32_t kNear = 0xE180731F, kOnProperty = 0xA7BCE98F, kAtSpots = 0xC604915F, kInGarage = 0x216993EA;
void enter(uint32_t place, uint32_t kind, uint32_t who, uint32_t area);
void leave(uint32_t place, uint32_t kind, uint32_t who, uint32_t area);
uint32_t who();  // the character played, as the game last said for any place. 0: it has not said yet

// The nearest water for a boat of that length by the player. Script threads only.
boats::Spot waterByPlayer(float length);
bool ownBoat(uint64_t model);  // whether the player has registered one of that kind
// Whether ordering a vehicle can work, and if not, why. Script threads only.
boats::Refuse refusal(bool boat);

}  // namespace hooks
