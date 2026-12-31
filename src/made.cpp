#include "made.h"

#include <intrin.h>
#include <windows.h>

#include <cmath>
#include <cstring>

#include "game.h"
#include "host.h"
#include "rows.h"
#include "where.h"

namespace made {
namespace {

template <class T> bool get(uint64_t at, T& out) { return at && rows::copy(&out, reinterpret_cast<const void*>(at), sizeof(T)); }

// ---- the game's block of this thread ----
// The game keeps its per-thread data in a thread-local slot: code reads the slot's number, then gs:[58] and the slot. The launcher puts a call of its own
// in place of each gs:[58] read, a stub that adds its own offset (65 48 8B r 25 58 00 00 00 / 48 8D r r d32 / C3): that offset is read from the first
// such place found, so the same works with the game's own reads (offset 0). The slot's number comes from the image's thread-local directory.
int64_t g_extra = -1;   // what the launcher adds to gs:[58]
uint32_t* g_slot = nullptr;
bool findSlot() {
    uint8_t* base = host::gameBase();
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    const IMAGE_DATA_DIRECTORY& d = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS];
    if (!d.VirtualAddress) return false;
    const auto* tls = reinterpret_cast<const IMAGE_TLS_DIRECTORY64*>(base + d.VirtualAddress);
    g_slot = reinterpret_cast<uint32_t*>(tls->AddressOfIndex);
    const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
    const uint8_t* from = base + s->VirtualAddress;
    const uint8_t* end = from + s->Misc.VirtualSize - 32;
    const uint8_t* slot = reinterpret_cast<const uint8_t*>(g_slot);
    for (const uint8_t* p = from; p < end; p++) {
        if (p[0] != 0x8B || (p[1] & 0xC7) != 5) continue;  // mov r32, [rip+d]
        int32_t rel;
        memcpy(&rel, p + 2, 4);
        if (p + 6 + rel != slot) continue;
        const uint8_t* q = p + 6;
        if (q[0] == 0x65 && q[1] == 0x48 && q[2] == 0x8B && q[4] == 0x25 && q[5] == 0x58) return g_extra = 0, true;
        if (q[0] != 0xE8) continue;
        memcpy(&rel, q + 1, 4);
        const uint8_t* t = q + 5 + rel;
        uint8_t b[17];
        if (!rows::copy(b, t, sizeof(b)) || b[0] != 0x65 || b[1] != 0x48 || b[2] != 0x8B || b[4] != 0x25 || b[5] != 0x58 || b[9] != 0x48 || b[10] != 0x8D ||
            b[16] != 0xC3)
            continue;
        int32_t extra;
        memcpy(&extra, b + 12, 4);
        if (extra < 0 || extra > 0x10000) continue;
        return g_extra = extra, true;
    }
    return false;
}
uint64_t threadBlock() {
    if (g_extra < 0 && !findSlot()) return 0;
    uint64_t block = 0;
    get(__readgsqword(0x58) + static_cast<uint64_t>(g_extra) + 8ull * *g_slot, block);
    return block;
}

// ---- tasks of this script program ----
// The create call hands back a task of a kind that the calling program has a number for (as in ViceHook's spawn.cpp, MIT, and in ViceGaragePics).
constexpr uint64_t kVehicleTask = 0xB160382E3F59FF92ull, kCreate = 0xE964952958DEF7B3ull;  // _CREATE_VEHICLE_FROM_SETUP_ASYNC
uint64_t program() {
    uint64_t context = 0, table = 0, fn = 0;
    if (!get(threadBlock() + 0x1478, context) || !get(context, table) || !get(table + 0x20, fn) || !fn) return 0;
    __try {
        return reinterpret_cast<uint64_t (*)(uint64_t)>(fn)(context);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
uint32_t token() {
    const uint64_t p = program();
    uint32_t n = 0;
    uint64_t table = 0;
    if (!p || !get(p + 0x144, n) || !get(p + 0x148, table)) return 0;
    for (uint32_t i = 0; i < n && i < 64; i++) {
        struct Range { uint64_t module, x; uint32_t first, end; } r{};
        uint64_t records = 0;
        if (!get(table + 24ull * i, r) || !get(r.module + 0x30, records) || !records || r.end < r.first || r.end - r.first > 200000) continue;
        for (uint32_t k = r.first; k < r.end; k++) {
            uint64_t kind = 0;
            if (get(records + (k - r.first) * 136ull + 0x10, kind) && kind == kVehicleTask) return k;
        }
    }
    return 0;
}
uint64_t heldTask(uint32_t handle) {
    uint64_t context = 0, list = 0, at = 0;
    uint32_t stride = 0;
    if (!get(threadBlock() + 0x1470, context) || !get(context + 0x1610, list) || !get(context + 0x161C, stride) || !list) return 0;
    if (!get(list + (handle >> 4 & 0xFFFFFF) * uint64_t{stride}, at)) return 0;
    return at & 0x00FFFFFFFFFFFFFFull;
}
bool callTwo(where::Place f, void* a, void* b) {
    __try {
        reinterpret_cast<void (*)(void*, void*)>(host::gameBase() + where::rva(f))(a, b);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
void presetBack(uint32_t id) {
    __try {
        reinterpret_cast<void (*)(uint32_t)>(host::gameBase() + where::rva(where::kPresetBack))(id);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

struct Job {
    uint32_t look = 0, preset = 0;
    uint64_t holder[4] = {};
    calls::Vec at;
    int frames = 0;
    bool on = false;
    void (*away)(const calls::Handle&) = nullptr;  // let go of
};
Job g_job;
void end(bool givePreset) {
    if (givePreset && g_job.preset) presetBack(g_job.preset);
    g_job = {};
}

}  // namespace

bool busy() {
    calls::Handle v;
    const Job was = g_job;
    if (!was.on || !was.away || poll(v) < 1) return g_job.on;
    // Its task is known by a number only: after another save that can be somebody else's. So only what is where this one was ordered is taken away.
    const calls::Vec p = calls::position(v);
    const bool ours = std::hypot(p.x - was.at.x, p.y - was.at.y) < 15;
    game::logf("nobody wants what was being made any more: %s", ours ? "taken away" : "it is not ours");
    if (ours) was.away(v);
    return false;
}
void letGo(void (*away)(const calls::Handle&)) {
    if (g_job.on) g_job.away = away;
}

static bool run(uint32_t look, uint32_t preset, uint64_t (&cells)[14], const calls::Vec& at, float heading) {
    const uint32_t type = token();
    if (!type) return game::logf("nothing can be made: no task type (thread %s)", g_extra < 0 ? "not found" : "found"), false;
    cells[3] = 0xFFFFFFFF00000000ull, cells[10] = 0xBF80000000000000ull, cells[13] = type;
    memcpy(&cells[4], &at, 12), memcpy(&cells[6], &heading, 4);
    const uint64_t task = host::nativeN(kCreate, cells, 14);
    g_job = {};
    if (!task || !callTwo(where::kPin, g_job.holder, reinterpret_cast<void*>(task)) || !static_cast<uint32_t>(g_job.holder[0])) return g_job = {}, game::logf("nothing can be made: the game gave no task"), false;
    g_job.look = look, g_job.preset = preset, g_job.at = at, g_job.on = true;
    return true;
}
bool startModel(uint64_t model, const calls::Vec& at, float heading) {
    if (g_job.on) return false;
    uint64_t cells[14] = {model};
    cells[7] = 0x10100;
    return run(0, 0, cells, at, heading);
}
bool start(uint32_t look, const calls::Vec& at, float heading) {
    if (g_job.on) return false;
    // A setup, as the game's delivery makes one (_BAKE_VEHICLE_SETUP_FROM_DATA): there are only 8, so it goes back as soon as the boat has its look.
    const uint32_t preset = static_cast<uint32_t>(host::native(0x07F708582FFBA237ull, {look, 0, 0}));
    if (!preset) return game::logf("the boat cannot be made from its setup: none free"), false;
    uint64_t cells[14] = {preset};
    cells[7] = 0xFFFFFFFF00010000ull, cells[8] = 0x1010000000000ull, cells[9] = 1;
    if (run(look, preset, cells, at, heading)) return true;
    presetBack(preset);
    return false;
}

int poll(calls::Handle& out) {
    if (!g_job.on) return -1;
    struct Task { uint64_t a, b, status, c, error, madeA, madeB; } t{};
    const uint64_t now = heldTask(static_cast<uint32_t>(g_job.holder[0]));
    if (!now || !get(now, t) || (t.status >> 16 & 0xFF) != 5) {
        // A task is let go of only once it is done: letting go of a running one spoils the game's memory (ViceHook). So it stays held if it never ends.
        if (++g_job.frames > 600) game::logf("the boat is not made after 600 frames"), g_job.on = false;
        return g_job.on ? 0 : -1;
    }
    callTwo(where::kUnpin, g_job.holder, nullptr);
    if (t.error || !(t.madeA || t.madeB)) return game::logf("the game did not make it"), end(true), -1;
    out = {t.madeA, t.madeB};
    if (g_job.away) return end(true), calls::exists(out) ? 1 : -1;  // it gets no look: it is nobody's. Not there: gone with the save before
    if (!g_job.look) return end(false), 1;
    // _EQUIP_VEHICLE_SETUP_FORCED with the setup, as the delivery does: it gives the setup back too.
    const bool on = host::native(0x0BD67FB8D7739376ull, {out.a, out.b, g_job.look, g_job.preset, 1}) & 0xFF;
    game::logf("the boat is made from its setup %08X after %d frames; its look: %s", g_job.preset, g_job.frames, on ? "yes" : "NO");
    end(!on);
    return 1;
}

}  // namespace made
