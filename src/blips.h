// The icons this mod puts on the map (blip_rules.h). Script fiber only.
#pragma once
#include <cstdint>

namespace blips {

bool there(int32_t id);
void remove(int32_t id);
void frame();  // every frame
void saveLoaded();

}  // namespace blips
