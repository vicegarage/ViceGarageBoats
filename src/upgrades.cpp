#include "upgrades.h"

#include <windows.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "game.h"
#include "game_calls.h"
#include "hooks.h"
#include "host.h"
#include "mods.h"
#include "script_file.h"
#include "vise.h"

namespace upgrades {

namespace {
constexpr int kMost = 400;  // as many as the game keeps vehicles
struct Entry { uint32_t look; Boat b; };
Entry g_all[kMost];
int g_count = 0;
SRWLOCK g_lock = SRWLOCK_INIT;
std::wstring g_file;
// The boats in the world that have theirs on: a boat made anew (another handle) gets them again.
struct On { uint64_t a, b; uint32_t look; };
On g_on[64];
int g_ons = 0;
uint64_t g_driveA = 0, g_driveB = 0;  // the one the player drives has the upgrades on
uint32_t g_driveLook = 0;
std::atomic<bool> g_tell{true};  // the pictures' mod does not know the newest yet

void write() {  // under the lock
    if (g_file.empty()) return;
    std::string text = "; ViceGarageBoats: what each registered boat got at Rub 'n' Tug (its look = engine propeller turbo, then slot:item)\n";
    char b[kLine];
    for (int i = 0; i < g_count; i++)
        if (g_all[i].b.any()) text.append(b, format(b, sizeof(b), g_all[i].look, g_all[i].b));
    FILE* f = nullptr;
    if (_wfopen_s(&f, g_file.c_str(), L"wb") || !f) return game::logf("the boats' upgrades could not be written");
    fwrite(text.data(), 1, text.size(), f);
    fclose(f);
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
    Boat b;
    for (int i = 0; i < g_count; i++)
        if (g_all[i].look == look) b = g_all[i].b;
    ReleaseSRWLockShared(&g_lock);
    return b;
}
void set(uint32_t look, const Boat& b) {
    AcquireSRWLockExclusive(&g_lock);
    int i = 0;
    while (i < g_count && g_all[i].look != look) i++;
    if (i == g_count && g_count < kMost) g_count++;
    if (i < g_count) g_all[i] = {look, b};
    write();
    ReleaseSRWLockExclusive(&g_lock);
    for (int k = 0; k < g_ons; k++)
        if (g_on[k].look == look) g_on[k] = g_on[--g_ons], k--;  // on again
    g_driveA = g_driveB = 0, g_tell = true;
}
void load(const wchar_t* folder) {
    AcquireSRWLockExclusive(&g_lock);
    g_file = std::wstring(folder) + L"\\ViceGarageBoats-upgrades.txt";
    g_count = 0;
    FILE* f = nullptr;
    if (!_wfopen_s(&f, g_file.c_str(), L"rb") && f) {
        char line[kLine + 8];
        while (g_count < kMost && fgets(line, sizeof(line), f))
            if (parse(line, g_all[g_count].look, g_all[g_count].b)) g_count++;
        fclose(f);
    }
    ReleaseSRWLockExclusive(&g_lock);
    if (g_count) game::logf("upgrades and mods of %d boats", g_count);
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
    static uint32_t all[kMost][2];
    AcquireSRWLockShared(&g_lock);
    const int n = g_count;
    for (int i = 0; i < n; i++) all[i][0] = g_all[i].look, all[i][1] = markOf(g_all[i].b);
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
