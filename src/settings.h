// What the player set in the menu, kept in ViceGarageBoats.ini beside the mod.
#pragma once
#include <cstdint>
#include <string>

#include "marinas.h"

namespace settings {
constexpr uint32_t kRegisterPercent = 100;
struct Settings {
    uint32_t dollars[marinas::kCount];
    uint32_t registering;  // the fee, in percent of the game's own
    int fuel;              // 1: boats use up fuel and have to be refuelled
};
Settings defaults();
Settings read(const std::string& text);
std::string write(const Settings&);

void load(void* module);
const std::wstring& folder();
Settings now();
void set(const Settings&);
void save();  // not from the menu's threads: it writes the file
}  // namespace settings
