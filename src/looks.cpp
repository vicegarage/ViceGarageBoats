#include "looks.h"

#include <windows.h>

#include <atomic>
#include <cstring>

#include "find.h"
#include "game.h"
#include "looks_prints.h"
#include "rows.h"

namespace looks {
namespace {

using namespace rows;
using namespace looks_where;

uint32_t g_at[kPlaces];
std::atomic<bool> g_ready{false};
// The list of the records' addresses; how many there are and room for how many stand right before it.
uint8_t* listAt(uint8_t* base) { return base + g_at[kLookList]; }
uint8_t* countAt(uint8_t* base) { return listAt(base) - 4; }
uint8_t* roomAt(uint8_t* base) { return listAt(base) - 8; }
// A record is 0xE0 bytes: +0 flags, +0x10 its key, +0x14 the seed, +0x18 two ids of the model, +0x20 the list of parts and paint {room, count, address},
// +0x60 the plate.
constexpr size_t kSize = 0xE0;

uint8_t* find(uint8_t* base, uint32_t key) {
    uint32_t n = 0;
    uint8_t* list = nullptr;
    if (!key || !copy(&n, countAt(base), 4) || !copy(&list, listAt(base), 8) || !list || n > 100000) return nullptr;
    for (uint32_t i = 0; i < n; i++) {
        uint8_t* r = nullptr;
        uint32_t k = 0;
        if (copy(&r, list + size_t(i) * 8, 8) && r && copy(&k, r + 0x10, 4) && k == key) return r;
    }
    return nullptr;
}

}  // namespace

void start(const uint8_t* image) {
    int bad = 0;
    g_ready = find::all(image, kPrints, kPrintCount, kFrom, kPlaces, g_at, bad, kImageSize);
    if (!g_ready) game::logf("boats a save lost can't be brought back here: the game's code for looks is not what was expected (%d of %d)", bad + 1, kPrintCount);
}
bool ready() { return g_ready; }
uint8_t* pool(uint8_t* base) { return g_ready ? base + g_at[kVehiclePool] : nullptr; }

bool read(uint8_t* base, uint32_t key, Look& out) {
    const uint8_t* there = g_ready ? find(base, key) : nullptr;
    uint8_t r[kSize];
    if (!there || !copy(r, there, sizeof(r))) return false;
    const uint32_t n = at<uint32_t>(r + 0x24);
    if (!n || n > kMostParts || !at<uint32_t>(r + 0x18)) return false;
    memcpy(out.flags, r, 16), out.seed = at<uint16_t>(r + 0x14), out.base = at<uint32_t>(r + 0x18), out.second = at<uint32_t>(r + 0x1C), memcpy(out.plate, r + 0x60, 8);
    out.parts.resize(n);
    return copy(out.parts.data(), at<void*>(r + 0x28), n * size_t(4));
}

uint32_t make(uint8_t* base, const Look& look, uint32_t wanted) {
    const uint32_t n = static_cast<uint32_t>(look.parts.size());
    if (!g_ready || !n || n > kMostParts) return 0;
    if (Look now; read(base, wanted, now) && sumOf(now) == sumOf(look)) return wanted;
    uint8_t* r = reinterpret_cast<uint8_t* (*)(size_t)>(base + g_at[kNewLook])(kSize);
    void* parts = reinterpret_cast<void* (*)(uint32_t, size_t)>(base + g_at[kListMemory])(16, n * size_t(4));
    if (!r || !parts) return 0;
    reinterpret_cast<void (*)(uint8_t*)>(base + g_at[kEmptyLook])(r);
    memcpy(parts, look.parts.data(), n * size_t(4));
    static uint32_t last = 0;
    uint32_t key = wanted && !find(base, wanted) ? wanted : (static_cast<uint32_t>(GetTickCount64()) + ++last) * 0x9E3779B1u | 1;
    while (find(base, key)) key += 2;
    for (int i = 0; i < 4; i++) at<uint32_t>(r + i * 4) = look.flags[i] & 3;  // it has its parts and its plate, and nothing else
    at<uint32_t>(r + 0x10) = key, at<uint16_t>(r + 0x14) = look.seed, at<uint32_t>(r + 0x18) = look.base, at<uint32_t>(r + 0x1C) = look.second;
    at<uint32_t>(r + 0x20) = at<uint32_t>(r + 0x24) = n, at<void*>(r + 0x28) = parts, memcpy(r + 0x60, look.plate, 8);
    uint32_t& count = at<uint32_t>(countAt(base));
    if (count == at<uint32_t>(roomAt(base))) reinterpret_cast<void (*)(uint32_t)>(base + g_at[kMoreLooks])(count + (count >= 2 ? count / 2 : 1));
    at<uint8_t**>(listAt(base))[count] = r;
    count++;
    return key;
}

}  // namespace looks
