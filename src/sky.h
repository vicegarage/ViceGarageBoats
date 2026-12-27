// When a boat is ordered with the old one in view, the camera looks up at the sky and back, as the delivery app for cars does it, and the old boat goes meanwhile (B-078).
#pragma once
#include "game_calls.h"

namespace sky {
void ordered();  // a boat was ordered: the next look may come
void look(const calls::Handle& ped, const calls::Handle& oldBoat);  // that boat has to go, and is in view. Does nothing when a look would be wrong now
void frame(const calls::Handle& ped);  // every frame
void saveLoaded();
}  // namespace sky
