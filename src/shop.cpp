#include "shop.h"

#include <windows.h>

#include <cmath>
#include <cstdio>

#include "boats.h"
#include "dock.h"
#include "game.h"
#include "gifts.h"
#include "listing.h"
#include "owned.h"
#include "sale.h"
#include "settings.h"
#include "shop_wire.h"
#include "shops.h"
#include "vise.h"

namespace shop {
namespace {

using calls::bits;
using calls::Handle;

constexpr char kState[] = "vicegarage.boatshop.state", kAsk[] = "vicegarage.boatshop.ask", kDo[] = "vicegarage.boatshop.do";
constexpr char kOpen[] = "ViceGarageBoats-shop";  // set while a boat is held: a copy of the mod that is loaded then lets it go
constexpr float kDegree = .0174532925f;

// ---- the script ----
vise_handle_t g_sub{};
SRWLOCK g_lock = SRWLOCK_INIT;
wire::Do g_todo[8];
int g_todos = 0;
bool g_here = false;
wchar_t g_script[MAX_PATH], g_art[MAX_PATH], g_artDir[MAX_PATH];

vise_str_view_t view(const char* s) { return {s, strlen(s)}; }
void emit(const char* name, const char* json) {
    const vise_host_api_v1* a = host::api();
    if (a && a->emit_event) a->emit_event(a->ctx, view(name), view(json), 0);
}
void VISE_CALL heard(void*, vise_str_view_t, vise_str_view_t payload) {
    char in[256];
    if (payload.len >= sizeof(in)) return;
    memcpy(in, payload.data, payload.len), in[payload.len] = 0;
    const wire::Do d = wire::readDo(in);
    AcquireSRWLockExclusive(&g_lock);
    if (d.what == wire::What::here) g_here = true;
    else if (d.what != wire::What::none && g_todos < 8) g_todo[g_todos++] = d;
    ReleaseSRWLockExclusive(&g_lock);
}
wire::Do next() {
    wire::Do d;
    AcquireSRWLockExclusive(&g_lock);
    if (g_todos) {
        d = g_todo[0];
        for (int i = 1; i < g_todos; i++) g_todo[i - 1] = g_todo[i];
        g_todos--;
    }
    ReleaseSRWLockExclusive(&g_lock);
    return d;
}
void forget() {
    AcquireSRWLockExclusive(&g_lock);
    g_todos = 0;
    ReleaseSRWLockExclusive(&g_lock);
}

bool resource(int id, const char*& data, DWORD& size) {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&resource), &m);
    const HRSRC r = m ? FindResourceW(m, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10)) : nullptr;  // RT_RCDATA
    const HGLOBAL g = r ? LoadResource(m, r) : nullptr;
    data = g ? static_cast<const char*>(LockResource(g)) : nullptr;
    size = r ? SizeofResource(m, r) : 0;
    return data && size;
}
bool put(const wchar_t* path, const char* head, const char* body, DWORD size) {
    const HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD n = 0, m = 0;
    const DWORD h = static_cast<DWORD>(strlen(head));
    const bool ok = (!h || (WriteFile(f, head, h, &n, nullptr) && n == h)) && WriteFile(f, body, size, &m, nullptr) && m == size;
    CloseHandle(f);
    return ok;
}
void writeScript() {
    wchar_t dir[MAX_PATH];
    const HMODULE core = GetModuleHandleW(L"vise_core.dll");
    if (!core || !GetModuleFileNameW(core, dir, MAX_PATH)) return game::logf("the shop's menu: VISE's folder wasn't found");
    if (wchar_t* cut = wcsrchr(dir, L'\\')) *cut = 0;
    wcscat_s(dir, L"\\scripts");
    CreateDirectoryW(dir, nullptr);
    swprintf_s(g_artDir, L"%s\\vicegarageboats_shop", dir);
    swprintf_s(g_script, L"%s\\vicegarageboats_shop.luau", dir);
    CreateDirectoryW(g_artDir, nullptr);
    const char *script = nullptr, *art = nullptr;
    DWORD scriptSize = 0, artSize = 0;
    char head[80] = "";
    const bool found = resource(201, script, scriptSize) && resource(202, art, artSize);
    if (found) {  // the game keeps a picture by its name, so a different one needs another name
        uint32_t sum = 2166136261u;
        for (DWORD i = 0; i < artSize; i++) sum = (sum ^ static_cast<uint8_t>(art[i])) * 16777619u;
        swprintf_s(g_art, L"%s\\art_%08x.png", g_artDir, sum);
        snprintf(head, sizeof(head), "local ART = \"vicegarageboats_shop/art_%08x.png\"\n", sum);
    }
    if (!found || !put(g_art, "", art, artSize) || !put(g_script, head, script, scriptSize))
        game::logf("the shop's menu could not be written to VISE's scripts folder");
}

// ---- the boat in the shop ----
float asFloat(uint64_t v) {
    const uint32_t u = static_cast<uint32_t>(v);
    float f;
    memcpy(&f, &u, 4);
    return f;
}
float body(const Handle& v) { return asFloat(host::native(0x81CC3E91BDEEC47Aull, {v.a, v.b})); }    // GET_VEHICLE_BODY_HEALTH
float engine(const Handle& v) { return asFloat(host::native(0xBC4DDF7E6F240053ull, {v.a, v.b})); }  // GET_VEHICLE_ENGINE_HEALTH
float lengthOf(const Handle& v) {
    alignas(16) float low[4] = {}, high[4] = {};
    const uint64_t model = host::native(0x6DEF2C9A2589560Cull, {v.a, v.b});
    if (!model) return 9;
    host::native(0x2FAB58182347222Aull, {model, reinterpret_cast<uint64_t>(low), reinterpret_cast<uint64_t>(high)});  // GET_MODEL_DIMENSIONS; it is loaded
    const float l = high[1] - low[1];
    return l > 1 && l < 60 ? l : 9;
}
// The game's text of that number. A boat's name has its item's.
void nameOf(uint32_t item, char* to, size_t cap, const char* none = "Boat") {
    alignas(16) char t[256] = {};
    host::native(0x5649534554584C47ull, {item, reinterpret_cast<uint64_t>(t), sizeof(t)});  // VISE::_GET_TEXT_LABEL
    t[sizeof(t) - 1] = 0;
    snprintf(to, cap, "%s", t[0] ? t : none);
}

struct Open {
    int shop = -1, handle = 0;
    Handle boat;
    float length = 9;
};
Open g_open;
shops::Gate g_gate;
wire::State g_state;
owned::List g_all;
char g_json[65536];

void noCamera() {
    host::native(0x1B6BD1B0CCD7EE98ull, {0, 0, 0, 1, 0, 0});  // RENDER_SCRIPT_CAMS
    if (g_open.handle) host::native(0x2802AEBAB1981F49ull, {static_cast<uint64_t>(g_open.handle), 0});  // DESTROY_CAM
    g_open.handle = 0;
}
void camera() {
    const shops::Shop& s = shops::kAll[g_open.shop];
    const float a = (s.heading + s.cam) * kDegree, d = g_open.length * .95f + 4;
    const float ux = -std::sin(a), uy = std::cos(a), z = 1.4f + g_open.length * .16f;
    const float x = s.x + ux * d, y = s.y + uy * d;
    // It looks past the boat on the left, so that the boat is to the right of the menu. Seen from the camera, left is (uy, -ux).
    const float aside = g_open.length * .22f, tx = s.x + uy * aside, ty = s.y - ux * aside;
    const float dx = tx - x, dy = ty - y, pitch = std::atan2(.6f - z, std::hypot(dx, dy)), yaw = std::atan2(-dx, dy);
    const int was = g_open.handle;
    g_open.handle = static_cast<int>(host::native(0xD81D29F467466460ull, {0x019286A9, calls::two(x, y), bits(z), bits(pitch), bits(yaw), bits(50.f), 1, 2}));  // CREATE_CAMERA_WITH_PARAMS
    host::native(0x9EC7FF3778D6A435ull, {static_cast<uint64_t>(g_open.handle), 1});  // SET_CAM_ACTIVE
    host::native(0x1B6BD1B0CCD7EE98ull, {1, 0, 0, 1, 0, 0});
    if (was) host::native(0x2802AEBAB1981F49ull, {static_cast<uint64_t>(was), 0});
}
void hold(const Handle& v, bool on) { host::native(0x294E68AB82610485ull, {v.a, v.b, on}); }  // FREEZE_ENTITY_POSITION
void minimap(bool on) { host::native(0xA1EA197B49682366ull, {on}); }                          // _SET_SHOW_MINIMAP_OVERRIDE

template <size_t N> void set(char (&to)[N], const char* s) { snprintf(to, N, "%s", s); }
uint32_t priceOf(const Handle& boat) {
    const boats::Kind* kind = dock::kindOf(boat);
    uint32_t price = 0;
    return kind && listing::price(kind->item, price) ? price : 0;
}

// What the menu shows now, from the game as it is.
void fill(uint8_t* base, const bool (&owned)[marinas::kCount]) {
    wire::State& s = g_state;
    s = {};
    const boats::Kind* kind = dock::kindOf(g_open.boat);
    const uint32_t price = priceOf(g_open.boat);
    owned::Money m;
    if (!owned::money(base, m)) game::logf("the player's money was not found"), m = {};
    wire::dollars(s.bank, sizeof(s.bank), m.dollars);
    set(s.title, shops::kAll[g_open.shop].name);
    if (kind) nameOf(kind->item, s.model, sizeof(s.model));
    const uint64_t model = host::native(0x6DEF2C9A2589560Cull, {g_open.boat.a, g_open.boat.b});
    if (const uint32_t maker = model ? static_cast<uint32_t>(host::native(0xC25D404CF77FA2CDull, {model})) : 0) nameOf(maker, s.make, sizeof(s.make), "");  // _GET_VEHICLE_MAKE_NAME_HASH_FROM_MODEL
    s.services = 4;
    const auto fact = [&s](const char* name, const char* text) { set(s.fact[s.facts].name, name), set(s.fact[s.facts].text, text), s.facts++; };
    char text[32];
    fact("Type", kind && kind->jetski ? "Jet ski" : "Boat");
    snprintf(text, sizeof(text), "%.0f ft", g_open.length * 3.28084f), fact("Length", text);
    if (const float kg = asFloat(host::native(0xA558E927B96DD88Cull, {g_open.boat.a, g_open.boat.b})); kg > 1 && kg < 1e6f)  // _GET_ENTITY_MASS
        wire::dollars(text, sizeof(text), static_cast<uint64_t>(kg * 2.20462f)), strcat_s(text, " lb"), fact("Weight", text);

    wire::Row& fix = s.service[0];
    set(fix.id, "repair"), set(fix.label, "Repair"), set(fix.title, "Repair"), set(fix.desc, "Repairs engine and collision damage."), set(fix.act, "BUY");
    if (const uint32_t cost = shops::repairDollars(body(g_open.boat), engine(g_open.boat), priceOf(g_open.boat))) {
        wire::dollars(fix.price, sizeof(fix.price), cost, "$");
        fix.lacking = fix.off = m.dollars < cost;
    } else fix.off = true, set(fix.icon, "check"), set(fix.status, "Repaired"), set(fix.sign, "check");

    const auto locked = [](wire::Row& r, const char* why) { r.off = true, set(r.icon, "lock"), set(r.sign, "lock"), set(r.status, why); };
    wire::Row& paint = s.service[1];
    set(paint.id, "respray"), set(paint.label, "Respray"), set(paint.title, "Respray"), set(paint.desc, "Change the vehicle color to reduce recognition."), set(paint.act, "SELECT");
    locked(paint, "Not available yet");

    wire::Row& reg = s.service[2];
    set(reg.id, "register"), set(reg.label, "Register"), set(reg.title, "Register"), set(reg.desc, "Swap plates and register this vehicle as yours."), set(reg.act, "BUY");
    int all = 0;
    for (int g = 0; g < marinas::kCount; g++) all += owned[g] ? marinas::kAll[g].count : 0;
    const int free = dock::freeBerths(base, owned);
    set(reg.icon, "boat");
    if (dock::isMine(g_open.boat)) reg.off = true, set(reg.icon, "check"), set(reg.sign, "check"), set(reg.status, "Registered");
    else if (!kind || !kind->keeps || !price) locked(reg, "This boat can't be registered");
    else {
        const uint32_t fee = sale::registerFee(price, settings::now().registering);
        wire::dollars(reg.price, sizeof(reg.price), fee, "$"), reg.lacking = m.dollars < fee;
        char t[40];
        snprintf(t, sizeof(t), "%d/%d Stored boats", all - free, all);
        if (!all) locked(reg, "You need a marina to register a boat");
        else if (free <= 0) locked(reg, t);
        else set(reg.sign, "boat"), set(reg.status, t), reg.off = reg.lacking;
    }

    wire::Row& sell = s.service[3];
    set(sell.id, "sell"), set(sell.label, "Sell"), set(sell.title, "Sell"), set(sell.desc, "Sell a vehicle to make money."), set(sell.act, "SELL");
    locked(sell, "Not available yet");

    if (!owned::read(base, g_all)) return;
    for (int i = 0; i < g_all.count && s.stored < 64; i++) {
        const owned::Vehicle& v = g_all.all[i];
        if (!v.boat || v.empty()) continue;
        wire::Row& r = s.boat[s.stored++];
        snprintf(r.id, sizeof(r.id), "%08X%08X", v.idHi, v.idLo);
        nameOf(v.key, r.label, sizeof(r.label));
        const int g = marinas::byItem(v.garage);
        set(r.icon, "boat"), set(r.sign, "boat"), set(r.status, g >= 0 ? marinas::kAll[g].name : "Not in a marina");
    }
}
void send() {
    if (wire::stateJson(g_state, g_json, sizeof(g_json))) emit(kState, g_json);
    else game::logf("the shop's menu is too big to send");
}

void close() {
    if (g_open.shop < 0) return;
    emit(kState, "{\"v\":1,\"open\":false}");
    noCamera(), minimap(true);
    if (calls::exists(g_open.boat)) hold(g_open.boat, false);
    SetEnvironmentVariableA(kOpen, nullptr);
    game::logf("the player leaves %s", shops::kAll[g_open.shop].name);
    g_open = {}, g_gate.shut();
}

void open(uint8_t* base, int at, const Handle& boat, const bool (&owned)[marinas::kCount]) {
    AcquireSRWLockShared(&g_lock);
    const bool here = g_here;
    ReleaseSRWLockShared(&g_lock);
    if (!here) {
        emit(kAsk, "{\"v\":1}");
        return host::subtitle("The boat shop's menu needs VISE's Luau scripts (vise-luau.asi, part of VISE's default install).");
    }
    const shops::Shop& s = shops::kAll[at];
    g_open = {}, g_open.shop = at, g_open.boat = boat, g_open.length = lengthOf(boat);
    SetEnvironmentVariableA(kOpen, "1");
    const float z = calls::position(boat).z;
    host::native(0xA3DF0FC3F6E71CA9ull, {boat.a, boat.b, calls::two(s.x, s.y), bits(z), bits(s.heading * kDegree), 0, 0, 0});  // _SET_ENTITY_COORDS_AND_HEADING_NO_OFFSET
    hold(boat, true), camera(), minimap(false), forget();
    fill(base, owned), send();
    game::logf("a boat of %.1f m is in %s", g_open.length, s.name);
}

void choose(uint8_t* base, const wire::Do& d, uint32_t inventory, const bool (&owned)[marinas::kCount]) {
    fill(base, owned);  // what counts is how it is now, not what the menu showed
    const wire::Row* r = nullptr;
    for (int i = 0; d.list == 1 && i < g_state.services; i++)
        if (!strcmp(g_state.service[i].id, d.id)) r = &g_state.service[i];
    if (!r || r->off) return send();
    g_state.busy = true, send();
    if (!strcmp(d.id, "repair")) {
        const uint32_t cost = shops::repairDollars(body(g_open.boat), engine(g_open.boat), priceOf(g_open.boat));
        owned::Money m;
        if (cost && owned::money(base, m) && gifts::spend(inventory, m, cost)) {
            host::native(0x562E51A9867EED7Dull, {g_open.boat.a, g_open.boat.b});  // SET_VEHICLE_FIXED
            game::logf("repaired for $%u", cost);
        } else host::subtitle("The boat could not be repaired.");
    } else if (!strcmp(d.id, "register") && !dock::enroll(base, g_open.boat, inventory, owned)) host::subtitle("The boat could not be registered.");
    fill(base, owned), send();
}

}  // namespace

void start() {
    writeScript();
    const vise_host_api_v1* a = host::api();
    if (!a || !a->subscribe_event || !a->emit_event) return game::logf("the shop's menu: this VISE has no events");
    if (const vise_status_t s = a->subscribe_event(a->ctx, view(kDo), heard, nullptr, &g_sub); s != VISE_OK) return game::logf("the shop's menu: no events: %s", vise_status_name(s));
    emit(kAsk, "{\"v\":1}");  // for a script that was there first
}
void stop() {
    if (g_open.shop >= 0) emit(kState, "{\"v\":1,\"open\":false}");
    const vise_host_api_v1* a = host::api();
    if (a && a->unsubscribe_event && (g_sub.id || g_sub.generation)) a->unsubscribe_event(a->ctx, g_sub), g_sub = {};
    if (g_script[0] && g_art[0]) DeleteFileW(g_script), DeleteFileW(g_art), RemoveDirectoryW(g_artDir);
}
void saveLoaded() { close(), g_gate.open(); }

void frame(uint8_t* base, const Handle& ped, const bool (&owned)[marinas::kCount]) {
    static bool first = true;
    const Handle v = calls::vehicleOf(ped);
    if (first) {
        first = false;
        char t[4];
        if (GetEnvironmentVariableA(kOpen, t, sizeof(t))) {  // the copy before went while a boat was in the shop
            noCamera(), minimap(true), SetEnvironmentVariableA(kOpen, nullptr), g_gate.shut();
            if (v) hold(v, false);
        }
    }
    if (g_open.shop >= 0) {
        if (!calls::exists(g_open.boat) || !(v == g_open.boat)) return close();
        const wire::Do d = next();
        if (d.what == wire::What::exit) return close();
        if (d.what == wire::What::row) choose(base, d, calls::inventoryOf(ped), owned);
        return;
    }
    if (!v) return;
    const calls::Vec p = calls::position(v);
    bool by = false;
    for (const shops::Shop& s : shops::kAll) by |= std::hypot(s.x - p.x, s.y - p.y) < shops::kGone + 5;
    if (!by) return g_gate.open();
    if (!dock::isBoat(v)) return;
    if (const int at = g_gate.ask(p.x, p.y, calls::speed(v)); at >= 0) open(base, at, v, owned);
}

}  // namespace shop
