// The marinas' own pictures in the game's realty app.
#pragma once
#include <cstdint>

namespace pictures {
// A marina's place in the game's tables points here for its picture: the two halves of its name. The copied garage's until ours is in.
uint32_t* nameOf(int marina);
// False: not yet, ask again later. Script fiber only.
bool show(int marina);
}  // namespace pictures
