#include "delivery.h"

#include <windows.h>

#include <atomic>
#include <cstdio>

#include "boat_rules.h"
#include "game.h"
#include "hoes.h"
#include "hooks.h"
#include "host.h"
#include "over.h"
#include "rows.h"
#include "where.h"

namespace delivery {
namespace {

// A message of the phone's screen: what happened, the place in its list, and what was pressed.
constexpr uint32_t kPhone = 0xC44A10D7, kFocus = 0x984750E7, kSelected = 0xB841988C, kRows = 0xC5A04DC4;
constexpr uint32_t kRow = 0x2550B557, kRequest = 0x07D79629, kFree = 0xABF982C7;  // a vehicle; on its page: bring it, and bring it for a credit
struct Call { uint64_t* args; uint64_t* ret; int32_t argc, retc; };
bool inApp() {
    alignas(16) uint64_t none[4] = {}, r[4] = {};
    Call c{none, r, 0, 1};
    reinterpret_cast<void (*)(Call*)>(host::gameBase() + where::rva(where::kScriptName))(&c);
    return static_cast<uint32_t>(r[0]) == kScript;
}

// The vehicle whose page is open: the app asks for the make of that one model when it opens a page. All on the game's script thread.
uint64_t g_page = 0;
void (*o_make)(Call*);
void hkMake(Call* c) {
    if (c->argc > 0 && inApp()) g_page = c->args[0];
    o_make(c);
}

std::atomic<boats::Refuse> g_said{boats::Refuse::no};
bool (*o_message)(uint32_t channel, uint32_t* out);
bool hkMessage(uint32_t channel, uint32_t* out) {
    const bool r = o_message(channel, out);
    uint32_t m[4];
    if (!r || channel != kPhone || !rows::copy(m, out, sizeof(m)) || m[0] != kSelected || !inApp()) return r;
    if (m[2] == kRow) g_page = 0;
    if ((m[2] != kRequest && m[2] != kFree) || !g_page) return r;
    const uint32_t focus[4] = {kFocus, 0, 0, kRows};
    if (hoes::on()) {  // a boat is ours to bring: the app hears that the button has the focus, so it orders nothing
        if (rows::copy(out, focus, sizeof(focus))) hoes::ordered(g_page, m[2] == kFree);
        return r;
    }
    // When it can't be brought the app hears instead that the button has the focus, so nothing is ordered or paid.
    const boats::Refuse why = hooks::refusal(false);
    if (why == boats::Refuse::no) return r;
    if (rows::copy(out, focus, sizeof(focus))) g_said = why;
    return r;
}

}  // namespace

void say() {
    const boats::Refuse why = g_said.exchange(boats::Refuse::no);
    if (why == boats::Refuse::no) return;
    const char* t = why == boats::Refuse::water ? "Boats are only delivered near open water."
                  : why == boats::Refuse::view  ? "You can see all the water nearby. Look the other way, then order the boat."
                  : why == boats::Refuse::berth ? "There is no free berth for the boat you use now."
                                                : "There is no free space for the car you use now.";
    host::subtitle(t);
    game::logf("the delivery app refuses: %s", t);
}

const char* add() {
    if (const char* no = over::hook(where::rva(where::kMakeName), &hkMake, &o_make)) return no;
    return over::hook(where::rva(where::kPeek), &hkMessage, &o_message);
}

}  // namespace delivery
