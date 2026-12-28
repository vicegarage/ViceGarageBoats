// What the player chose, the same for all saves, kept in ViceGarageBoats.ini beside the mod. The marinas' prices and which are yours for free are set there only,
// with the game closed, by the words and rules of ViceGarage.ini: the phone app has no buying in it.
#pragma once
#include <cstdint>
#include <string>

#include "marinas.h"

#define VGB_BRIANS  // for the test, which is shared with older branches: Brian's Marina has a line by its name
namespace settings {
constexpr uint32_t kRegisterPercent = 100;
struct Settings {
    uint32_t dollars[marinas::kCount];
    uint32_t registering;  // the fee, in percent of the game's own
    int fuel;              // 1: boats use up fuel and have to be refuelled
    uint32_t give;         // bit per marina: handed out for free in every save played, as soon as the save is loaded
};
Settings defaults();
Settings read(const std::string& text);  // a line that makes no sense counts as not there
std::string write(const Settings&);
bool complete(const std::string& text);  // false: a file from before the free marinas' line, or before Brian's
// Handed out without buying: named in give, or priced 0 (the realty app does not list a marina that costs nothing).
bool isFree(const Settings&, int marina);

void load(void* module);
const std::wstring& folder();
Settings now();
void set(const Settings&);
void save();  // not from the menu's threads: it writes the file
}  // namespace settings
