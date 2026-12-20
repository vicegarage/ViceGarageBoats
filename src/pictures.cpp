#include "pictures.h"

#include <windows.h>

#include <cstddef>
#include <cstdio>
#include <vector>

#include <vise/game_ui.hpp>

#include "game.h"
#include "marinas.h"
#include "paint.h"
#include "rows.h"

// How it works: a property's picture is a texture in a set of its own, and the app asks for it by the set's 64-bit name. VISE makes such
// a set out of pixels (its interface of the game's screens, not part of the plugin interface).
namespace pictures {
namespace {

constexpr uint32_t kLike[2] = {0x2C433B00, 0x1729F503};  // the first picture of the garage ours are copied from
uint32_t (*g_names)[2];

const vise_gameui_api_v1* screens() {
    static vise_gameui_api_v1 api{};
    if (api.size) return &api;
    using Get = int(VISE_CALL*)(void*, uint32_t);
    const HMODULE core = GetModuleHandleW(L"vise_core.dll");
    const auto get = core ? reinterpret_cast<Get>(reinterpret_cast<void*>(GetProcAddress(core, "vise_core_get_gameui_api"))) : nullptr;
    vise_gameui_api_v1 now{};
    if (!get || !get(&now, sizeof(now)) || !now.available || now.size < offsetof(vise_gameui_api_v1, picture_rgba) + sizeof(now.picture_rgba) || !now.picture_rgba) return nullptr;
    api = now;
    return &api;
}

}  // namespace

uint32_t* nameOf(int marina) {
    if (!g_names) {  // the game keeps the address: it must outlive a reload of the mod
        auto* n = reinterpret_cast<uint32_t(*)[2]>(rows::memory(sizeof(uint32_t[2]) * marinas::kCount));
        if (!n) return nullptr;
        for (int i = 0; i < marinas::kCount; i++) n[i][0] = kLike[0], n[i][1] = kLike[1];
        g_names = n;
    }
    return g_names[marina];
}

bool show(int marina) {
    const vise_gameui_api_v1* api = screens();
    uint32_t* mine = nameOf(marina);
    if (!api || !mine) return false;
    constexpr int kSide = 512;
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&nameOf), &self);
    const HRSRC found = FindResourceW(self, MAKEINTRESOURCEW(marinas::kAll[marina].home), MAKEINTRESOURCEW(10));  // 10: RCDATA
    const HGLOBAL held = found && SizeofResource(self, found) == kSide * kSide / 2 ? LoadResource(self, found) : nullptr;
    const void* stored = held ? LockResource(held) : nullptr;
    if (!stored) return false;
    LARGE_INTEGER a, b, f;
    QueryPerformanceCounter(&a);
    std::vector<uint8_t> p(size_t{kSide} * kSide * 4);
    paint::unpack(static_cast<const uint8_t*>(stored), kSide, kSide, p.data());
    char name[40];
    snprintf(name, sizeof(name), "vicegarage_marina_%d", marinas::kAll[marina].home);
    uint64_t key = 0;
    const vise_status_t r = api->picture_rgba(api->ctx, name, kSide, kSide, p.data(), p.size(), &key);
    QueryPerformanceCounter(&b), QueryPerformanceFrequency(&f);
    game::logf("picture %s: status %d, key %016llX, %.2f ms", name, static_cast<int>(r), static_cast<unsigned long long>(key), (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart);
    if (r != VISE_OK || !key) return false;
    InterlockedExchange64(reinterpret_cast<volatile LONG64*>(mine), static_cast<LONG64>(key));
    return true;
}

}  // namespace pictures
