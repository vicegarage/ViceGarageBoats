#include "hoes.h"

#include <windows.h>

#include <atomic>

#include "boats.h"
#include "bring.h"
#include "game.h"
#include "owned.h"
#include "script_file.h"
#include "shop_wire.h"

namespace hoes {
namespace {

constexpr char kState[] = "vicegarage.boathoes.state", kDo[] = "vicegarage.boathoes.do";
vise_handle_t g_sub{};
ScriptFile g_file;
std::atomic<int> g_asked{-1};  // 1: the tile was pressed, 0: the page is gone
std::atomic<bool> g_on{false};
std::atomic<uint64_t> g_order{0};
std::atomic<bool> g_credit{false};
constexpr uint32_t kFee = 100;  // what the game's own delivery takes

void VISE_CALL heard(void*, vise_str_view_t, vise_str_view_t payload) {
    char in[128], v[8], what[16];
    if (payload.len >= sizeof(in)) return;
    memcpy(in, payload.data, payload.len), in[payload.len] = 0;
    if (!shop::wire::value(in, "v", v, sizeof(v)) || atoi(v) != 1 || !shop::wire::value(in, "what", what, sizeof(what))) return;
    if (!strcmp(what, "open")) g_asked = 1;
    else if (!strcmp(what, "gone")) g_asked = 0;
}

}  // namespace

void start() {
    g_file.write(203, 204, L"vicegarageboats_hoes");
    const vise_host_api_v1* a = host::api();
    if (!a || !a->subscribe_event || !a->emit_event) return game::logf("Boat Hoes: this VISE has no events");
    if (const vise_status_t s = a->subscribe_event(a->ctx, view(kDo), heard, nullptr, &g_sub); s != VISE_OK) game::logf("Boat Hoes: no events: %s", vise_status_name(s));
}
void stop() {
    g_on = false, bring::stop();
    const vise_host_api_v1* a = host::api();
    if (a && a->unsubscribe_event && (g_sub.id || g_sub.generation)) a->unsubscribe_event(a->ctx, g_sub), g_sub = {};
    g_file.remove();
}
void saveLoaded() { g_asked = -1, g_on = false, g_order = 0, bring::forget(); }
bool on() { return g_on; }
void ordered(uint64_t model, bool credit) { g_credit = credit, g_order = model; }

void frame(uint8_t* base, const calls::Handle& ped) {
    if (const int a = g_asked.exchange(-1); a >= 0) {
        g_on = a == 1;
        game::logf(a ? "Boat Hoes opens" : "Boat Hoes is closed");
        emit(kState, a ? "{\"v\":1,\"boats\":true}" : "{\"v\":1,\"boats\":false}");  // the script opens the page only now, so its list is right
    }
    if (const uint64_t model = g_order.exchange(0)) {
        static owned::List all;
        const owned::Vehicle* boat = nullptr;
        if (owned::read(base, all))
            for (int i = 0; i < all.count && !boat; i++)
                if (const owned::Vehicle& v = all.all[i]; v.boat && v.look && !v.empty())
                    if (const boats::Kind* k = boats::byItem(v.key); k && host::native(0x745232A5EAF4CDBFull, {k->model}) == model) boat = &v;
        game::logf("Boat Hoes: %016llX is ordered%s", model, boat ? "" : ", but no such boat was found");
        if (boat) bring::order(base, ped, model, boat->look, g_credit ? 0 : kFee);
    }
    bring::frame(ped);
}

}  // namespace hoes
