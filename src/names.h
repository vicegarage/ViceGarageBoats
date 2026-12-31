// The marinas' names. The game shows a place by the text whose number is the place's own, and has none for ours.
#pragma once
#include <cstdint>

namespace names {
// Null when the game finds our names from now on, otherwise why not. host::unhook takes it back.
const char* add();
// The player got this marina: what the car delivery app's notice about a bought property is to say, once the phone is put away.
void got(int marina);
// The picture of our phone app, by the 64-bit name VISE gave it: a bought marina's notice shows it, once it is known.
void appPicture(uint64_t name);
// The map's words in the game's language: when it has changed. From the mod's script.
void speak();
}  // namespace names
