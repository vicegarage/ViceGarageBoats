// ViceGarageBoats: boats of your own in the game's own garage system. A VISE plugin (entry.h).
#include "entry.h"
#include "family.h"
#include "game.h"
#include "host.h"
#include "marina.h"
#include "menu.h"

namespace {

constexpr char kVersion[] = "0.1.1";

const char* start() {
    if (const char* why = marina::supported()) return why;
    if (!marina::start()) return "its thread could not be started";
    menu::join(kVersion);
    return nullptr;
}

void stop() {
    family::leave();
    marina::stop();
}

void script() {
    game::logf("%s loaded on game build %u", kVersion, host::gameBuild());
    marina::script();
}

}  // namespace

const entry::Mod entry::mod{"ViceGarageBoats", kVersion, start, stop, script};
