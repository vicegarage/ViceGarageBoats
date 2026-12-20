#include "delivery.h"

#include <windows.h>

#include <atomic>
#include <cstdio>

#include "game.h"
#include "host.h"
#include "over.h"
#include "rows.h"
#include "where.h"

namespace delivery {
namespace {

constexpr int kMost = 400;
struct Asked { uint64_t model; bool boat; } g_asked[kMost];  // all on the game's script thread
int g_count = 0;
ULONGLONG g_last = 0;

// A message of the phone's screen: what happened, the place in its list, and for a row that comes into focus its number over all lists.
constexpr uint32_t kPhone = 0xC44A10D7, kFocus = 0x984750E7, kSelected = 0xB841988C, kRows = 0xC5A04DC4, kRequest = 0x07D79629;
struct Call { uint64_t* args; uint64_t* ret; int32_t argc, retc; };
bool inApp() {
    alignas(16) uint64_t none[4] = {}, r[4] = {};
    Call c{none, r, 0, 1};
    reinterpret_cast<void (*)(Call*)>(host::gameBase() + where::rva(where::kScriptName))(&c);
    return static_cast<uint32_t>(r[0]) == kScript;
}

int g_row = -1;
bool (*o_message)(uint32_t channel, uint32_t* out);
bool hkMessage(uint32_t channel, uint32_t* out) {
    const bool r = o_message(channel, out);
    uint32_t m[4];
    if (!r || channel != kPhone || !rows::copy(m, out, sizeof(m)) || (m[0] != kFocus && m[0] != kSelected) || !inApp()) return r;
    if (m[0] == kFocus && m[3] == kRows) g_row = static_cast<int>(m[2]);
    if (m[0] == kSelected) {
        char t[700];
        int n = snprintf(t, sizeof(t), "delivery app: selected %X %X %X, last row %d, asked:", m[1], m[2], m[3], g_row);
        for (int i = 0; i < g_count && n < 660; i++) n += snprintf(t + n, sizeof(t) - n, " %08X%s", static_cast<uint32_t>(g_asked[i].model), g_asked[i].boat ? "B" : "");
        game::logf("%s", t);
    }
    return r;
}

}  // namespace

void asked(uint64_t model, bool boat) {
    const ULONGLONG now = GetTickCount64();
    if (now - g_last > 1500) g_count = 0;  // opened anew
    g_last = now;
    if (g_count < kMost) g_asked[g_count++] = {model, boat};
}

const char* add() { return over::hook(where::rva(where::kPeek), &hkMessage, &o_message); }

}  // namespace delivery
