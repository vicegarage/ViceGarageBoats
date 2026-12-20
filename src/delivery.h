// The delivery app on the phone: which of the player's vehicles is being ordered, and saying no to what can't be brought.
#pragma once
#include <cstdint>

namespace delivery {
constexpr uint32_t kScript = 0x5B5EEFFE;
// The app asks of every registered vehicle whether it is a boat, one after the other, when it opens.
void asked(uint64_t model, bool boat);
void say();  // from the mod's script, every frame: why the app has just said no
// Null when the app's messages are heard, otherwise why not.
const char* add();
}  // namespace delivery
