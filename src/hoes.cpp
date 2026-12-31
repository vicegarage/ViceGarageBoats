#include "hoes.h"
#include "moor.h"

#include <windows.h>

#include <algorithm>

#include "boats.h"
#include "bring.h"
#include "carried.h"
#include "game.h"
#include "marinas.h"
#include "names.h"
#include "owned.h"
#include "script_file.h"
#include "shop_wire.h"
#include "words.h"

namespace hoes {
namespace {

constexpr char kState[] = "vicegarage.boathoes.state", kDo[] = "vicegarage.boathoes.do";
constexpr uint32_t kFee = 100;  // what the game's own delivery takes
enum class What { none, show, order, route };
struct Do { What what = What::none; uint32_t look = 0; };
vise_handle_t g_sub{};
ScriptFile g_file;
SRWLOCK g_lock = SRWLOCK_INIT;
Do g_todo;
owned::List g_all;

void VISE_CALL heard(void*, vise_str_view_t, vise_str_view_t payload) {
    char in[160], v[8], what[16], id[24] = "";
    if (payload.len >= sizeof(in)) return;
    memcpy(in, payload.data, payload.len), in[payload.len] = 0;
    if (!shop::wire::value(in, "v", v, sizeof(v)) || atoi(v) != 1 || !shop::wire::value(in, "what", what, sizeof(what))) return;
    shop::wire::value(in, "id", id, sizeof(id));
    if (!strcmp(what, "picture")) return names::appPicture(strtoull(id, nullptr, 16));
    const Do d{!strcmp(what, "open") ? What::show : !strcmp(what, "order") ? What::order : !strcmp(what, "route") ? What::route : What::none, strtoul(id, nullptr, 16)};
    AcquireSRWLockExclusive(&g_lock);
    if (d.what != What::none && (d.what != What::show || g_todo.what == What::none)) g_todo = d;  // an order is never lost to a question
    ReleaseSRWLockExclusive(&g_lock);
}
Do next() {
    AcquireSRWLockExclusive(&g_lock);
    const Do d = g_todo;
    g_todo = {};
    ReleaseSRWLockExclusive(&g_lock);
    return d;
}
uint64_t modelOf(const owned::Vehicle& v) {
    const boats::Kind* k = boats::byItem(v.key);
    return k ? host::native(0x745232A5EAF4CDBFull, {k->model}) : 0;
}

static unsigned g_ordered = 0;  // orders taken since the start: the app puts the phone away when this changes
void send(uint8_t* base, const calls::Handle& ped) {
    static char json[32000];
    static constexpr const char* kTexts[] = {EN("My Boats"), EN("You have no registered boats."), EN("Request"), EN("Brought by truck, on its trailer."), EN("Delivered to the water near you."),
                                              EN("Set Destination"), EN("Your boat. Our girls. No questions asked.")};
    if (shop::wire::wordsJson(kTexts, static_cast<int>(sizeof(kTexts) / sizeof(kTexts[0])), json, sizeof(json), words::get)) emit("vicegarage.boathoes.words", json);
    shop::wire::Out o{json, sizeof(json)};
    char price[16];
    snprintf(price, sizeof(price), "$%u", kFee);
    char ordered[12];
    snprintf(ordered, sizeof(ordered), "%u", g_ordered);
    o.raw("{\"v\":1"), o.field("price", price), o.field("ordered", ordered), o.raw(",\"boats\":[");
    const owned::Vehicle* list[128];
    int n = 0;
    if (owned::read(base, g_all))
        for (int i = 0; i < g_all.count && n < 128; i++)
            if (const owned::Vehicle& v = g_all.all[i]; v.boat && !v.empty() && v.look) list[n++] = &v;
    std::stable_sort(list, list + n, [](const owned::Vehicle* a, const owned::Vehicle* b) { return marinas::byItem(a->garage) < marinas::byItem(b->garage); });
    for (int i = 0; i < n && o.n < 6200; i++) {  // VISE drops a message much longer than that
        const int g = marinas::byItem(list[i]->garage);
        char id[12];
        alignas(16) char name[256] = {};
        snprintf(id, sizeof(id), "%08X", list[i]->look);
        host::native(0x5649534554584C47ull, {list[i]->key, reinterpret_cast<uint64_t>(name), sizeof(name)});  // VISE::_GET_TEXT_LABEL
        name[60] = 0;
        o.raw(i ? ",{\"id\":" : "{\"id\":"), o.str(id), o.field("name", name[0] ? name : TR("Boat")), o.field("place", g >= 0 ? marinas::kAll[g].name : TR("Not in a marina"));
        const char* why = bring::refusal(base, ped, modelOf(*list[i]), list[i]->look, kFee);
        o.field("why", words::get(why)), o.flag("road", !*why && bring::byRoad()), o.flag("marina", g >= 0), o.raw("}");
    }
    o.raw("]}");
    if (o.ok) emit(kState, json);
    else game::logf("Boat Hoes: the list is too big to send");
}

}  // namespace

void start() {
    g_file.write(203, 204, L"vicegarageboats_hoes", 205);
    const vise_host_api_v1* a = host::api();
    if (!a || !a->subscribe_event || !a->emit_event) return game::logf("Boat Hoes: this VISE has no events");
    if (const vise_status_t s = a->subscribe_event(a->ctx, view(kDo), heard, nullptr, &g_sub); s != VISE_OK) game::logf("Boat Hoes: no events: %s", vise_status_name(s));
}
void stop() {
    bring::stop(), moor::stop(), carried::stop();
    const vise_host_api_v1* a = host::api();
    if (a && a->unsubscribe_event && (g_sub.id || g_sub.generation)) a->unsubscribe_event(a->ctx, g_sub), g_sub = {};
    g_file.remove();
}
void saveLoaded() { next(), bring::forget(); }

void frame(uint8_t* base, const calls::Handle& ped) {
    if (const Do d = next(); d.what == What::show) send(base, ped);
    else if (d.what != What::none && owned::read(base, g_all)) {
        const owned::Vehicle* v = d.look ? g_all.byLook(d.look) : nullptr;
        const int g = v ? marinas::byItem(v->garage) : -1;
        const uint64_t model = v && v->boat ? modelOf(*v) : 0;
        game::logf("Boat Hoes: %s of %08X%s", d.what == What::order ? "order" : "route", d.look, model ? "" : ": no such boat");
        if (model && d.what == What::order && bring::order(base, ped, model, d.look, kFee)) g_ordered++, send(base, ped);  // the app closes, and the phone with it
        else if (model && g >= 0) host::native(0x43D5F41AED047FF0ull, {calls::bits(marinas::kAll[g].at.x), calls::bits(marinas::kAll[g].at.y), calls::bits(marinas::kAll[g].at.z), 0});  // _SET_NEW_WAYPOINT_AT_COORD
    }
    bring::frame(ped);
}

}  // namespace hoes
