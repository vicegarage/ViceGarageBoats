// Registering a boat: the player drives it into a marina's dock, as into a pay and spray.
#pragma once
#include <cstdint>

#include "game_calls.h"
#include "marinas.h"

namespace dock {
// From the script, a few times a second. Takes some frames when it registers one.
void look(uint8_t* gameBase, const calls::Handle& ped, const calls::Vec& at, const bool (&owned)[marinas::kCount]);
void berthLeftOver(uint8_t* gameBase, uint32_t inventory, const bool (&owned)[marinas::kCount]);  // from the script, a few times a second
int freeBerths(uint8_t* gameBase, const bool (&owned)[marinas::kCount]);
void saveLoaded();
bool isBoat(const calls::Handle& vehicle);  // a boat or a jet ski
}  // namespace dock
