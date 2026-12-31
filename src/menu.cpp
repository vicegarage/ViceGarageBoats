#include "menu.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <utility>

#include <windows.h>

#include "family.h"
#include "marinas.h"
#include "sale.h"
#include "settings.h"
#include "where.h"
#include "words.h"

namespace menu {
namespace {

std::atomic<bool> g_done[marinas::kCount];
constexpr int kFee = 0, kFuel = 1, kRows = 2;

// The two rows on top, when a save lost something: bring it back, forget it.
struct Top { int count = 0; std::string label, note, ask, forget; };
SRWLOCK g_lock = SRWLOCK_INIT;
Top g_missing;
std::vector<Earlier> g_earlier;
std::vector<uint32_t> g_shown;  // the lists as the app shows them now; the script's thread only, as rows and press are
std::atomic<int> g_top{0};      // how many rows it shows on top
std::atomic<ULONGLONG> g_moved{0};  // when that changed
std::atomic<uint64_t> g_asked{0};  // what << 32 | when
void ask(What what, uint32_t when = 0) { g_asked = static_cast<uint64_t>(what) << 32 | when; }
int top(family::Row* out) {
    AcquireSRWLockShared(&g_lock);
    const Top t = g_missing;
    ReleaseSRWLockShared(&g_lock);
    for (int i = 0; i < t.count; i++) {
        family::Row& r = out[i] = {sizeof(family::Row), 0};
        words::fill(r.label, "{text}", {{"text", i ? TR("Forget them") : t.label.c_str()}});
        words::fill(r.note, "{text}", {{"text", i ? TR("For boats and marinas you don't want back.") : t.note.c_str()}});
        const std::string& ask = i ? t.forget : t.ask;
        if (ask.empty()) continue;
        r.does = family::kCanSelect;
        words::fill(r.select, i ? TR("forget them") : TR("bring them back"));
        words::fill(r.ask, "{text}", {{"text", ask.c_str()}});
    }
    return t.count;
}

int32_t rows(family::Row* out, int32_t room) {
    if (room < kRows + 2 + kMostEarlier) return 0;
    const int above = top(out);
    if (g_top.exchange(above) != above) g_moved = GetTickCount64();
    out += above;
    const settings::Settings s = settings::now();
    family::Row& f = out[kFee] = {sizeof(family::Row), family::kCanChange};
    words::fill(f.label, TR("Registering a boat"));
    s.registering ? static_cast<void>(snprintf(f.value, sizeof(f.value), "%u%%", s.registering)) : words::fill(f.value, TR("Free"));
    words::fill(f.options, "{free}|25%|50%|75%|100%|125%|150%|175%|200%|225%|250%|275%|300%|325%|350%|375%|400%", {{"free", TR("Free")}});
    words::fill(f.note, TR("At Rub 'n' Tug Marine. 100% is what the game asks for a car of its price."));
    family::Row& u = out[kFuel] = {sizeof(family::Row), family::kCanChange};
    words::fill(u.label, TR("Boats need fuel"));
    words::fill(u.value, s.fuel ? TR("On") : TR("Off"));
    words::fill(u.options, "{on}|{off}", {{"on", TR("On")}, {"off", TR("Off")}});
    words::fill(u.note, TR("Boats use up fuel. Stop beside a pump on a dock to fill up."));
    AcquireSRWLockShared(&g_lock);
    const std::vector<Earlier> lists = g_earlier;
    ReleaseSRWLockShared(&g_lock);
    std::vector<uint32_t> shown;
    for (const Earlier& e : lists) {
        family::Row& r = out[kRows + shown.size()] = {sizeof(family::Row), family::kCanSelect};
        words::fill(r.label, "{text}", {{"text", lost_texts::label(e.missing).c_str()}});
        words::fill(r.state, "{text}", {{"text", e.state.c_str()}});
        words::fill(r.note, "{text}", {{"text", lost_texts::note(e.missing).c_str()}});
        words::fill(r.select, TR("bring them back"));
        words::fill(r.ask, "{text}", {{"text", lost_texts::ask(e.missing).c_str()}});
        shown.push_back(e.when);
    }
    if (shown != g_shown) g_shown = shown, g_moved = GetTickCount64();
    return above + kRows + static_cast<int32_t>(shown.size());
}

void press(int32_t row, int32_t key) {
    if (GetTickCount64() - g_moved < 700) return;  // the app still showed the rows as they were before: another one would be hit
    if (row >= 0 && row < g_top) {
        if (key == family::kSelect) ask(row ? What::forget : What::bring);
        return;
    }
    row -= g_top;
    if (row >= kRows && row - kRows < static_cast<int32_t>(g_shown.size()) && key == family::kSelect) return ask(What::earlier, g_shown[row - kRows]);
    if (row < 0 || row >= kRows || key == family::kSelect) return;
    settings::Settings s = settings::now();
    if (row == kFuel) s.fuel = !s.fuel;
    else if (key == family::kRight) s.registering = s.registering + sale::kPercentStep < sale::kMostPercent ? s.registering + sale::kPercentStep : sale::kMostPercent;
    else s.registering = s.registering > sale::kPercentStep ? s.registering - sale::kPercentStep : 0;
    settings::set(s);
}

family::Section g_section{sizeof(family::Section), 20, "ViceGarageBoats", "", rows, press};

}  // namespace

void join(const char* version) {
    snprintf(g_section.version, sizeof(g_section.version), "%s", version);
    family::join(&g_section);
}
void missing(const lost_texts::Count& c, bool bringing) {
    Top t;
    if (bringing) t.count = 1, t.label = TR("Bringing them back..."), t.note = TR("One moment.");
    else if (c.any()) t.count = 2, t.label = lost_texts::label(c), t.note = lost_texts::note(c), t.ask = c.can() ? lost_texts::ask(c) : "", t.forget = lost_texts::forget(c);
    AcquireSRWLockExclusive(&g_lock);
    g_missing = std::move(t);
    ReleaseSRWLockExclusive(&g_lock);
}
Ask asked() {
    const uint64_t a = g_asked.exchange(0);
    return {static_cast<What>(a >> 32), static_cast<uint32_t>(a)};
}
void earlier(const std::vector<Earlier>& all) {
    std::vector<Earlier> some(all.begin(), all.begin() + std::min<size_t>(all.size(), kMostEarlier));
    AcquireSRWLockExclusive(&g_lock);
    g_earlier.swap(some);
    ReleaseSRWLockExclusive(&g_lock);
}
bool isDone(int marina) { return g_done[marina]; }
bool wanted(int marina) { return !g_done[marina] && settings::isFree(settings::now(), marina); }
void done(int marina) { g_done[marina] = true; }
void forget() {
    g_asked = 0;
    for (std::atomic<bool>& d : g_done) d = false;
}

}  // namespace menu
