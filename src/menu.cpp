#include "menu.h"

#include <atomic>
#include <cstdio>
#include <cstring>

#include "family.h"
#include "marinas.h"
#include "sale.h"
#include "settings.h"
#include "where.h"

namespace menu {
namespace {

using marinas::kAll;
using marinas::kCount;
std::atomic<State> g_state[kCount];
std::atomic<bool> g_want[kCount];
constexpr int kFee = kCount, kFuel = kFee + 1, kDefaults = kFuel + 1;  // the rows below the marinas

void dollars(char (&to)[32], uint32_t n) {  // $1,000,000
    if (n >= 1000000) snprintf(to, sizeof(to), "$%u,%03u,%03u", n / 1000000, n / 1000 % 1000, n % 1000);
    else if (n >= 1000) snprintf(to, sizeof(to), "$%u,%03u", n / 1000, n % 1000);
    else snprintf(to, sizeof(to), "$%u", n);
}

void spotsOf(const marinas::Marina& m, char* to, size_t size) {  // "4 small and 1 medium berth"
    const char* const names[] = {"small", "medium", "big"};
    int kinds = 0, said = 0, last = 0;
    size_t n = 0;
    for (const sizes::Size z : {sizes::Size::small, sizes::Size::medium, sizes::Size::big}) kinds += marinas::countOf(m, z) > 0;
    for (int z = 0; z < sizes::kCount; z++)
        if (const int c = marinas::countOf(m, static_cast<sizes::Size>(z)))
            n += snprintf(to + n, size - n, "%s%d %s", !said ? "" : said + 1 == kinds ? " and " : ", ", c, names[z]), said++, last = c;
    snprintf(to + n, size - n, last == 1 ? " berth" : " berths");
}

int32_t rows(family::Row* out, int32_t room) {
    if (room <= kDefaults) return 0;
    const settings::Settings s = settings::now();
    for (int g = 0; g < kCount; g++) {
        family::Row& r = out[g] = {sizeof(family::Row), family::kCanChange | family::kSlider};
        r.place = sale::pricePlace(s.dollars[g]);
        const State is = g_state[g];
        const bool coming = g_want[g] && is != State::owned;
        snprintf(r.label, sizeof(r.label), "%s", kAll[g].name);
        int berths = 0;
        for (int z = 0; z < sizes::kCount; z++) berths += marinas::countOf(kAll[g], static_cast<sizes::Size>(z));
        // "|": the app's list shows what follows in the price's place
        snprintf(r.state, sizeof(r.state), "%d berths%s", berths, coming ? "|Yours soon" : is == State::owned ? "|Owned" : is == State::forSale ? "  \u00b7  For sale" : is == State::notYet ? "  \u00b7  Not on sale yet" : "");
        dollars(r.value, s.dollars[g]);
        char spots[48];
        spotsOf(kAll[g], spots, sizeof(spots));
        if (coming) snprintf(r.note, sizeof(r.note), "Yours as soon as you are back in the game.");
        else if (is == State::owned) snprintf(r.note, sizeof(r.note), "%s. Yours in this save.", spots);
        else if (is == State::notYet) snprintf(r.note, sizeof(r.note), "%s. In the realty app from home %d on.", spots, kAll[g].home);
        else snprintf(r.note, sizeof(r.note), "%s. For sale in the realty app.", spots);
        if (coming || is == State::owned || is == State::unknown) continue;
        r.does |= family::kCanSelect;
        snprintf(r.select, sizeof(r.select), "get it for free");
        snprintf(r.ask, sizeof(r.ask), "Get %s for free? It will be yours in this save, as if you had bought it.", kAll[g].name);
    }
    family::Row& f = out[kFee] = {sizeof(family::Row), family::kCanChange};
    snprintf(f.label, sizeof(f.label), "Registering a boat");
    s.registering ? snprintf(f.value, sizeof(f.value), "%u%%", s.registering) : snprintf(f.value, sizeof(f.value), "Free");
    snprintf(f.options, sizeof(f.options), "Free|25%%|50%%|75%%|100%%|125%%|150%%|175%%|200%%|225%%|250%%|275%%|300%%|325%%|350%%|375%%|400%%");
    snprintf(f.note, sizeof(f.note), "At Rub 'n' Tug Marine. 100%% is what the game asks for a car of its price.");
    family::Row& u = out[kFuel] = {sizeof(family::Row), family::kCanChange};
    snprintf(u.label, sizeof(u.label), "Boats need fuel");
    snprintf(u.value, sizeof(u.value), "%s", s.fuel ? "On" : "Off");
    snprintf(u.options, sizeof(u.options), "On|Off");
    snprintf(u.note, sizeof(u.note), "Boats use up fuel. Stop beside a pump on a dock to fill up.");
    family::Row& r = out[kDefaults] = {sizeof(family::Row), family::kCanSelect};
    snprintf(r.label, sizeof(r.label), "Restore default prices");
    snprintf(r.note, sizeof(r.note), "The marina prices and the fee back to what they were.");
    snprintf(r.select, sizeof(r.select), "restore");
    snprintf(r.ask, sizeof(r.ask), "Put all prices for boats back to the defaults?");
    return kDefaults + 1;
}

void press(int32_t row, int32_t key) {
    if (row < 0 || row > kDefaults) return;
    settings::Settings s = settings::now();
    const int way = key == family::kRight ? 1 : -1;
    if (row == kDefaults) {
        const settings::Settings d = settings::defaults();
        memcpy(s.dollars, d.dollars, sizeof(s.dollars)), s.registering = d.registering;
    } else if (key == family::kSelect) {
        if (row < kCount) g_want[row] = true;
        return;
    } else if (row == kFee) {
        s.registering = way < 0 ? (s.registering > sale::kPercentStep ? s.registering - sale::kPercentStep : 0) : s.registering + sale::kPercentStep < sale::kMostPercent ? s.registering + sale::kPercentStep : sale::kMostPercent;
    } else if (row == kFuel) {
        s.fuel = !s.fuel;
    } else {
        s.dollars[row] = sale::otherPrice(s.dollars[row], way);
    }
    settings::set(s);
}

family::Section g_section{sizeof(family::Section), 20, "ViceGarageBoats", "", rows, press};

}  // namespace

void join(const char* version) {
    snprintf(g_section.version, sizeof(g_section.version), "%s", version);
    family::join(&g_section);
}
void set(int marina, State s) { g_state[marina] = s; }
bool wanted(int marina) { return g_want[marina]; }
void done(int marina) { g_want[marina] = false; }
void forget() {
    for (int g = 0; g < kCount; g++) g_want[g] = false, g_state[g] = State::unknown;
}

}  // namespace menu
