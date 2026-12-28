#include "counted.h"

#include <windows.h>

#include "delivery.h"
#include "find.h"
#include "game.h"
#include "host.h"
#include "marinas.h"
#include "over.h"
#include "owned.h"
#include "tag_prints.h"
#include "where.h"

namespace counted {
namespace {

struct Call { uint64_t* args; uint64_t* ret; int32_t argc, retc; };
using Native = void (*)(Call*);
// The game's garage script, which also runs the Pay 'n' Spray, asks every property of the player whether it has this tag, and counts the vehicles in those that do,
// whatever they are. A marina is made after a garage's likeness, so it has it: to that script it says no.
constexpr uint32_t kStoresVehicles = 0xBCB1B9BB;
Native o_tag, o_forget;

uint32_t script() {
    alignas(16) uint64_t none[4] = {}, r[4] = {};
    Call c{none, r, 0, 1};
    reinterpret_cast<Native>(host::gameBase() + where::rva(where::kScriptName))(&c);
    return static_cast<uint32_t>(r[0]);
}
void hkTag(Call* c) {  // item, tag, 0
    const bool marina = c->argc > 1 && static_cast<uint32_t>(c->args[1]) == kStoresVehicles && marinas::byItem(static_cast<uint32_t>(c->args[0])) >= 0;
    o_tag(c);
    if (marina && script() == delivery::kScript) c->ret[0] = 0;
}
// When a save is loaded the same script takes away the look of every vehicle it did not find in a garage: the boats' too, now that it does not look for them in the
// marinas. Without its look a boat can't be put in its berth or brought, and the next save keeps it that way (2026-12-27). So a registered boat's look stays.
void hkForget(Call* c) {  // look
    static owned::List all;  // the script's thread only
    const uint32_t look = c->argc > 0 ? static_cast<uint32_t>(c->args[0]) : 0;
    if (look) {
        if (!owned::read(host::gameBase(), all)) return;  // not to be told whose it is: a look too many does no harm
        if (const owned::Vehicle* v = all.byLook(look); v && v->boat) return;
    }
    o_forget(c);
}

}  // namespace

const char* start(const uint8_t* image) {
    static uint32_t at[tag_where::kPlaces];
    int bad = 0;
    if (!find::all(image, tag_where::kPrints, tag_where::kPrintCount, tag_where::kFrom, tag_where::kPlaces, at, bad, tag_where::kImageSize)) return "the game's code is not what was expected";
    if (const char* why = over::hook(at[tag_where::kForgetLook], &hkForget, &o_forget)) return why;  // first, and never the other without it
    return over::hook(at[tag_where::kHasTag], &hkTag, &o_tag);
}

}  // namespace counted
