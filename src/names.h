// The marinas' names. The game shows a place by the text whose number is the place's own, and has none for ours.
#pragma once
#include <cstdint>

namespace names {
// Null when the game finds our names from now on, otherwise why not. host::unhook takes it back.
const char* add();
}  // namespace names
