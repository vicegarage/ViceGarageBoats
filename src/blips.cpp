#include "blips.h"

#include "blip_rules.h"
#include "game.h"
#include "host.h"

namespace blips {
namespace {

struct Game {
    bool placed(int32_t id) {  // GET_BLIP_COORDS
        uint64_t z = 0;
        const uint64_t xy = host::native(0x684259FCDFE3CE68ull, {static_cast<uint32_t>(id)}, &z);
        return xy || static_cast<uint32_t>(z);
    }
    bool mine(int32_t id) { return host::native(0xBF7F4C4E327D05E8ull, {static_cast<uint32_t>(id)}) & 0xFF; }  // DOES_BLIP_EXIST
    bool remove(int32_t id) {  // REMOVE_BLIP puts 0 in place of the number when it has done it
        alignas(16) int32_t at[4] = {id};
        host::native(0xB8555AB50D3C3625ull, {reinterpret_cast<uint64_t>(at)});
        return !at[0];
    }
};
Keeper<Game> g_keeper;

}  // namespace

bool there(int32_t id) { return g_keeper.there(id); }
void remove(int32_t id) {
    if (!id) return;
    g_keeper.remove(id);
    if (g_keeper.there(id))  // GET_HASH_OF_THIS_SCRIPT_NAME
        game::logf("icon %d can't be removed under the game script %08X: later", id, static_cast<uint32_t>(host::native(0xA3D9B69F43D36D80ull, {})));
}
void frame() {
    const auto count = [] {
        int n = 0;
        for (const int32_t l : g_keeper.leaving) n += l != 0;
        return n;
    };
    const int before = count();
    if (!before) return;
    g_keeper.frame();
    if (const int after = count(); after != before) game::logf("%d icons left behind are removed now", before - after);
}
void saveLoaded() { g_keeper.forget(); }

}  // namespace blips
