#include "upgrades.h"

#include <windows.h>

#include <atomic>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "game.h"
#include "game_calls.h"
#include "hooks.h"
#include "host.h"
#include "mods.h"
#include "owned.h"
#include "script_file.h"
#include "vise.h"
#include "vise/game_ui.hpp"
#include "work.h"

namespace upgrades {

namespace {
SRWLOCK g_lock = SRWLOCK_INIT;
work::List g_save;         // of the save that is loaded: it decides (work.h)
work::File g_kept;         // of the file
uint32_t g_when = 0;       // when g_save was last changed
uint64_t g_generation = ~0ull;  // of the save it was read from, VISE's number (~0: to be read again)
bool g_inSave = false;     // it can be kept in the save
bool g_dirty = false;      // the save does not have the newest yet
bool g_unreadFile = false;  // the file is there and can't be read: nothing is written over it
std::wstring g_file;
// The boats in the world that have theirs on: a boat made anew (another handle) gets them again.
struct On { uint64_t a, b; uint32_t look; };
On g_on[64];
int g_ons = 0;
uint64_t g_driveA = 0, g_driveB = 0;  // the one the player drives has the upgrades on
uint32_t g_driveLook = 0;
std::atomic<bool> g_tell{true};  // the pictures' mod does not know the newest yet

uint32_t clock() {
    FILETIME t;
    GetSystemTimeAsFileTime(&t);
    return work::seconds(static_cast<uint64_t>(t.dwHighDateTime) << 32 | t.dwLowDateTime);
}
bool readFile() {  // under the lock. False: it is there and can't be read
    HANDLE h = CreateFileW(g_file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND;
    LARGE_INTEGER size{};
    FILETIME t{};
    DWORD got = 0;
    std::string text;
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart < 16 << 20 && GetFileTime(h, nullptr, nullptr, &t);
    if (ok) text.resize(static_cast<size_t>(size.QuadPart)), ok = text.empty() || (ReadFile(h, text.data(), static_cast<DWORD>(text.size()), &got, nullptr) && got == text.size());
    CloseHandle(h);
    if (ok) work::read(text, work::seconds(static_cast<uint64_t>(t.dwHighDateTime) << 32 | t.dwLowDateTime), g_kept);
    return ok;
}
void write() {  // under the lock. Whole or not at all
    if (g_file.empty() || g_unreadFile) return;
    const std::string text = work::write(g_kept);
    const std::wstring fresh = g_file + L".new";
    FILE* f = nullptr;
    bool ok = !_wfopen_s(&f, fresh.c_str(), L"wb") && f;
    if (ok) ok = fwrite(text.data(), 1, text.size(), f) == text.size(), ok = !fclose(f) && ok;
    if (!ok || !MoveFileExW(fresh.c_str(), g_file.c_str(), MOVEFILE_REPLACE_EXISTING)) game::logf("the boats' upgrades could not be written to their file");
}
const Boat* find(uint32_t look) {  // under the lock
    const Boat* b = g_save.find(look);
    return b ? b : g_kept.boats.find(look);
}

// ---- in the save ----
// VISE keeps blobs under names in each story save. It reads a name at a load only when it was asked for before, so the first asking is at the mod's start.
constexpr const char* kNames[work::kPieces] = {"ViceGarageBoats.work", "ViceGarageBoats.work2", "ViceGarageBoats.work3"};
const vise_gameui_api_v1* saves() {
    static vise_gameui_api_v1 api{};
    if (api.size) return &api;
    using Get = int(VISE_CALL*)(void*, uint32_t);
    const HMODULE core = GetModuleHandleW(L"vise_core.dll");
    const auto get = core ? reinterpret_cast<Get>(reinterpret_cast<void*>(GetProcAddress(core, "vise_core_get_gameui_api"))) : nullptr;
    vise_gameui_api_v1 now{};
    if (!get || !get(&now, sizeof(now)) || !now.available || now.size < offsetof(vise_gameui_api_v1, save_data_set) + sizeof(now.save_data_set) || !now.save_data_get || !now.save_data_set) return nullptr;
    api = now;
    return &api;
}
void say(int what, const char* text) {  // once in a row
    static int said = 0;
    if (said != what) said = what, game::logf("%s", text);
}
bool store() {  // under the lock. True: the save that is made next has it all
    static char bytes[work::kRoom];
    const vise_gameui_api_v1* api = saves();
    if (!api || !g_inSave) return false;
    int fitted = 0;
    const size_t n = work::pack(g_save, g_when, bytes, fitted);
    for (int i = 0; i < work::kPieces; i++) {
        const size_t from = i * work::kPiece < n ? i * work::kPiece : n, size = n - from < work::kPiece ? n - from : work::kPiece;
        if (api->save_data_set(api->ctx, kNames[i], g_generation, bytes + from, static_cast<uint32_t>(size)) != VISE_OK) return false;  // while a save is read: later again
    }
    g_dirty = false;
    if (fitted < g_save.count) say(4, "not all boats' upgrades fit into the save: the file has them all");
    return fitted == g_save.count;
}
void again() {  // under the lock: all boats in the world get theirs anew
    g_ons = 0, g_driveA = g_driveB = 0, g_tell = true;
}
void sync() {  // whether another save was loaded: its boats' work
    static char bytes[work::kRoom];
    AcquireSRWLockExclusive(&g_lock);
    if (g_unreadFile && readFile()) g_unreadFile = false, g_generation = ~0ull, again(), game::logf("the boats' upgrades: the file can be read now, %d boats", g_kept.boats.count);
    const vise_gameui_api_v1* api = saves();
    uint64_t generation[work::kPieces] = {};
    size_t n = 0;
    bool there = api != nullptr, known = true;
    for (int i = 0; there && i < work::kPieces; i++) {
        uint32_t size = 0;
        int32_t present = 0;
        there = api->save_data_get(api->ctx, kNames[i], &generation[i], bytes + n, static_cast<uint32_t>(work::kPiece), &size, &present) == VISE_OK && generation[i] == generation[0];
        known &= present >= 0;
        if (present > 0) n += size;
    }
    if (!api) say(1, "the boats' upgrades are only kept in their file: this VISE has no data of mods in saves");
    if (there && generation[0] != g_generation) {
        g_generation = generation[0], g_dirty = false;
        const work::Got got = known ? work::unpack(bytes, n, g_save, g_when) : work::Got::nothing;
        if (!known) g_save.count = 0, g_when = 0;
        g_inSave = known && got != work::Got::newer;  // what is not known is not written over
        if (!g_inSave) say(2, known ? "the boats' upgrades in this save are from a newer version: the file is used, and the save's stay as they are" : "the boats' upgrades in this save were not read: the file is used");
        if (got == work::Got::broken) say(3, "the boats' upgrades in this save are damaged: the file is used");
        if (g_inSave && !g_unreadFile) {
            if (g_save.count) game::logf("upgrades and mods of %d boats in this save", g_save.count);
            const uint32_t before = g_when;
            if (work::meet(g_save, g_when, g_kept)) game::logf("the file's are newer than this save's: taken from there");
            g_dirty = g_when != before;
            if (work::copyMissing(g_save, g_kept)) write();
        }
        again();
    }
    if (g_dirty) store();
    ReleaseSRWLockExclusive(&g_lock);
}
}  // namespace

void overlay(const Boat& b, mods::On& o) {
    for (int i = 0; i < b.mods; i++) {
        const Mod& m = b.mod[i];
        if (m.item == kNone && needed(m.slot)) continue;  // taken off in a version that let one: the motor it was made with
        bool more = false;  // the first of a slot takes the place of what it was made with, the others lie beside it
        for (int k = 0; k < i; k++) more |= b.mod[k].slot == m.slot;
        if (more) mods::add(o, m.slot, m.item);
        else mods::set(o, m.slot, m.item == kNone ? 0 : m.item);
    }
}
Boat of(uint32_t look) {
    AcquireSRWLockShared(&g_lock);
    const Boat* const found = find(look);
    const Boat b = found ? *found : Boat{};
    ReleaseSRWLockShared(&g_lock);
    return b;
}
void set(uint32_t look, const Boat& b) {
    sync();
    AcquireSRWLockExclusive(&g_lock);
    const uint32_t now = clock();
    bool inSave = false;
    if (g_inSave) inSave = g_save.put(look, b), g_when = now, g_dirty = true, inSave = store() && inSave;
    if (!inSave) g_kept.legacy = now;  // the file alone has it: it goes before what the save has
    if (b.any()) g_kept.boats.put(look, b);
    else g_kept.boats.drop(look);
    write();
    for (int k = 0; k < g_ons; k++)
        if (g_on[k].look == look) g_on[k] = g_on[--g_ons], k--;  // on again
    g_driveA = g_driveB = 0, g_tell = true;
    ReleaseSRWLockExclusive(&g_lock);
}
void adopt() {
    static owned::List all;
    if (!owned::read(host::gameBase(), all)) return;
    AcquireSRWLockExclusive(&g_lock);
    int some = 0;
    if (g_inSave && !g_unreadFile)
        for (int i = 0; i < all.count; i++)
            if (all.all[i].boat && work::adopt(g_save, all.all[i].look, g_kept)) g_dirty = true, some += g_save.find(all.all[i].look)->any();
    if (some) game::logf("upgrades and mods of %d boats go from the file into the save", some);
    ReleaseSRWLockExclusive(&g_lock);
}
void load(const wchar_t* folder) {
    AcquireSRWLockExclusive(&g_lock);
    g_file = std::wstring(folder) + L"\\ViceGarageBoats-upgrades.txt";
    g_unreadFile = !readFile();
    if (g_unreadFile) game::logf("the file with the boats' upgrades can't be read now: tried again");
    else if (g_kept.boats.count) game::logf("upgrades and mods of %d boats in the file", g_kept.boats.count);
    ReleaseSRWLockExclusive(&g_lock);
    sync();
}

namespace {
bool exists(uint64_t a, uint64_t b) { return calls::exists(calls::Handle{a, b}); }
uint64_t g_shopA = 0, g_shopB = 0;  // the boat in a boat shop: the shop puts on it what it shows
void dress(const hooks::Twin& v, uint32_t look) {  // its mods, once for each time it is made
    if (v.a == g_shopA && v.b == g_shopB) return;
    for (int k = 0; k < g_ons; k++)
        if (g_on[k].a == v.a && g_on[k].b == v.b && g_on[k].look == look) return;
    const Boat b = of(look);
    if (b.mods) {
        const calls::Handle boat{v.a, v.b};
        mods::On want;
        if (!mods::on(boat, want)) return;  // the next time round
        overlay(b, want);
        if (b.in(mods::kDirtSlot)) mods::wash(boat);  // restored at Rub 'n' Tug: the game makes a boat dirty
        static struct { uint64_t a, b; int times; } round[16];  // several times round until all is on, as things of one slot go on only when it is empty
        static int next = 0;
        int k = 0;
        while (k < 16 && !(round[k].a == v.a && round[k].b == v.b)) k++;
        if (k == 16) k = next, next = (next + 1) % 16, round[k] = {v.a, v.b, 0};
        if (!mods::become(boat, want) && ++round[k].times < 6) return;
        round[k] = {};
    }
    if (b.mods) game::logf("boat %08X: its %d mods on", look, b.mods);
    if (g_ons == 64) g_ons--;
    g_on[g_ons++] = {v.a, v.b, look};
}
}  // namespace

void inShop(uint64_t a, uint64_t b) { g_shopA = a, g_shopB = b; }
void keep() {
    sync();
    for (int k = 0; k < g_ons; k++)  // those that are gone
        if (!exists(g_on[k].a, g_on[k].b)) g_on[k] = g_on[--g_ons], k--;
    hooks::Twin t;
    uint32_t look = 0;
    for (int i = 0; i < 64 && hooks::made(i, t, look); i++)
        if (look && exists(t.a, t.b)) dress(t, look);
    const calls::Handle v = calls::vehicleOf(calls::player());
    const uint32_t drive = v ? hooks::lookOf(v.a, v.b) : 0;
    if (v.a == g_driveA && v.b == g_driveB && drive == g_driveLook) return;
    g_driveA = v.a, g_driveB = v.b, g_driveLook = drive;
    if (!drive) return;
    const Levels l = of(drive).up;
    const Effect e = effectOf(l);
    host::native(0xAD41E5E73182066Bull, {v.a, v.b, calls::bits(e.power)});     // SET_VEHICLE_CHEAT_POWER_INCREASE
    host::native(0x8B353295CA526C73ull, {v.a, v.b, calls::bits(e.topSpeed)});  // MODIFY_VEHICLE_TOP_SPEED: percent more
    if (l.any()) game::logf("boat %08X: upgrades on (power x%.2f, top speed +%.0f%%)", drive, e.power, e.topSpeed);
}

// ---- for the pictures (upgrades.h) ----
uint32_t markOf(const Boat& b) {
    uint32_t h = 2166136261u;
    bool any = false;
    for (int i = 0; i < b.mods; i++) {
        if (b.mod[i].slot == mods::kDirtSlot) continue;  // no dirt in a picture anyway
        any = true;
        for (const uint32_t x : {b.mod[i].slot, b.mod[i].item})
            for (int k = 0; k < 4; k++) h = (h ^ (x >> 8 * k & 255)) * 16777619u;
    }
    return any ? h ? h : 1 : 0;
}
namespace {
constexpr char kAsk[] = "vicegarage.boats.marks.ask", kMarks[] = "vicegarage.boats.marks", kDress[] = "vicegarage.boats.dress", kDressed[] = "vicegarage.boats.dressed";
vise_handle_t g_askSub{}, g_dressSub{};
struct Copy { uint32_t look; uint64_t a, b; int round; ULONGLONG next; } g_copy{};  // the one to get its boat's work on
void tellMarks() {
    static uint32_t all[2 * work::kMost][2];
    AcquireSRWLockShared(&g_lock);
    int n = 0;
    for (int i = 0; i < g_save.count; i++) all[n][0] = g_save.all[i].look, all[n++][1] = markOf(g_save.all[i].b);
    for (int i = 0; i < g_kept.boats.count; i++)
        if (const work::Entry& e = g_kept.boats.all[i]; !g_save.find(e.look)) all[n][0] = e.look, all[n++][1] = markOf(e.b);
    ReleaseSRWLockShared(&g_lock);
    char json[1100];
    for (int i = 0; i < n;) {
        int at = snprintf(json, sizeof(json), "{\"v\":1,\"marks\":\"");
        for (const int end = i + 50 < n ? i + 50 : n; i < end; i++) at += snprintf(json + at, sizeof(json) - at, "%08X:%08X ", all[i][0], all[i][1]);
        snprintf(json + at, sizeof(json) - at, "\"}");
        emit(kMarks, json);
    }
}
void VISE_CALL asked(void*, vise_str_view_t, vise_str_view_t) {  // at once: the one who asks looks at them right after
    if (g_shopA) g_tell = true;
    else g_tell = false, tellMarks();
}
void VISE_CALL dressIt(void*, vise_str_view_t, vise_str_view_t payload) {
    char in[128];
    if (payload.len >= sizeof(in)) return;
    memcpy(in, payload.data, payload.len), in[payload.len] = 0;
    const char* p = strstr(in, "\"boat\":\"");
    unsigned int look = 0;
    unsigned long long a = 0, b = 0;
    if (p && sscanf_s(p + 8, "%X %llX %llX", &look, &a, &b) == 3) g_copy = {look, a, b, 0, 0};
}
}  // namespace
void startSharing() {
    const vise_host_api_v1* a = host::api();
    if (!a || !a->subscribe_event || !a->emit_event) return;
    a->subscribe_event(a->ctx, view(kAsk), asked, nullptr, &g_askSub), a->subscribe_event(a->ctx, view(kDress), dressIt, nullptr, &g_dressSub);
}
void stopSharing() {
    const vise_host_api_v1* a = host::api();
    for (vise_handle_t* h : {&g_askSub, &g_dressSub})
        if (a && a->unsubscribe_event && (h->id || h->generation)) a->unsubscribe_event(a->ctx, *h), *h = {};
}
void share() {
    if (!g_shopA && g_tell.exchange(false)) tellMarks();  // not in the middle of the shopping: one new picture after it, not one for each thing bought
    const ULONGLONG now = GetTickCount64();
    if (!g_copy.look || now < g_copy.next) return;
    g_copy.next = now + 100;
    const calls::Handle copy{g_copy.a, g_copy.b};
    if (!calls::exists(copy)) return void(g_copy = {});
    const Boat b = of(g_copy.look);
    mods::On want;
    bool done = false;
    if (mods::on(copy, want)) overlay(b, want), done = mods::become(copy, want);
    if (!done && ++g_copy.round < 12) return;  // as in dress(): several times round until all is on
    char json[64];
    snprintf(json, sizeof(json), "{\"v\":1,\"boat\":\"%08X %08X\"}", g_copy.look, markOf(b));
    game::logf("boat %08X: its %d mods on the copy for its picture%s", g_copy.look, b.mods, done ? "" : ", as far as they go on");
    g_copy = {};
    emit(kDressed, json);
}

}  // namespace upgrades
