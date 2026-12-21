// The boats lying in their berths. The berths are no parking spots of the game's (the user, 2026-12-21: marinas only look like garages, the game
// counts no spots in them), so the game never puts a boat out there: this does, near an owned marina, each made from its saved setup.
#pragma once
#include <cstdint>

#include "game_calls.h"
#include "marinas.h"

namespace moor {

void frame(uint8_t* gameBase, const calls::Handle& ped, const bool (&owned)[marinas::kCount]);  // every frame while the game is played
void saveLoaded();  // what lay there belongs to the save before
void stop();        // the mod goes: the boats it put out go too

}  // namespace moor
