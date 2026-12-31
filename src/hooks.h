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

// What the hooks have to know, told by the mod's script.
struct Now {
    uint32_t inventory = 0;  // of the character played
    float x = 0, y = 0, z = 0;
    bool berth = false;  // a free one in the player's marinas
};
void tell(const Now&);
void eye(const boats::Eye&);  // the camera, every frame
bool hitBetween(float x, float y, float top, float bottom);  // whether something solid is met on the way down there. Script threads only
bool isOwn(uint64_t a, uint64_t b);  // whether that vehicle (its handle) is one of the registered boats: made by the game as one, or registered since
uint32_t lookOf(uint64_t a, uint64_t b);  // its saved look, 0 when it is none of them
void own(uint64_t a, uint64_t b, uint32_t look);  // it has been registered with that look
void tidy(bool (*exists)(uint64_t a, uint64_t b));  // now and then: forgets the ones that are gone, before the list is full
void recall();  // the list of the copy before a hot reload
struct Twin { uint64_t a = 0, b = 0; };
// Of two vehicles that are the same registered boat, the one to take away: the older, but never the one the player is in. a 0: there are none.
Twin twin(uint64_t inA, uint64_t inB, bool (*exists)(uint64_t a, uint64_t b));
void disown(uint64_t a, uint64_t b);  // it is on its way out: no longer one of them
Twin withLook(uint32_t look, bool (*exists)(uint64_t a, uint64_t b));  // the vehicle that is that registered boat now; a 0: none
bool made(int i, Twin& vehicle, uint32_t& look);  // the i-th of those vehicles, for i from 0; false: no such one
int loads();  // goes up each time the game reads its places anew or frees them: another save

// Telling the game that a character came to a place or left it. Kinds: near it (the stored vehicles are put out then), on the property,
// and in the garage itself (frozen ones are let go).
constexpr uint32_t kNear = 0xE180731F, kOnProperty = 0xA7BCE98F, kInGarage = 0x216993EA;
void enter(uint32_t place, uint32_t kind, uint32_t who, uint32_t area);
void leave(uint32_t place, uint32_t kind, uint32_t who, uint32_t area);


// Water for a boat of that length by the player, where the player does not look. Script threads only.
struct Hull { float x, y, heading, length, width; };  // another vehicle on the water, to be kept clear of
boats::Way waterByPlayer(float length, const boats::Spot* from = nullptr, float width = 0, const Hull* others = nullptr, int count = 0);
// Whether ordering a vehicle can work, and if not, why. Script threads only.
boats::Refuse refusal(bool boat);

}  // namespace hooks
