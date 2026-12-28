#include "where.h"

#include <windows.h>

#include <cstdio>

#include "game.h"

namespace where {
namespace {
uint32_t g_at[kPlaces];
bool g_done = false;
static_assert(kPrintCount <= find::kMostPrints, "find::all takes no more prints than that");
}  // namespace

const char* look(const uint8_t* image) {
    if (g_done) return nullptr;
    static char why[100];
    const ULONGLONG from = GetTickCount64();
    int bad = 0;
    if (!find::all(image, kPrints, kPrintCount, kFrom, kPlaces, g_at, bad, kImageSize)) {
        snprintf(why, sizeof(why), "the game's code is not what was expected (%d of %d)", bad + 1, kPrintCount);
        return why;
    }
    g_done = true;
    game::logf("all %d places in the game found, in %llu ms", static_cast<int>(kPlaces), GetTickCount64() - from);
    return nullptr;
}
uint32_t rva(Place p) { return g_at[p]; }

}  // namespace where
