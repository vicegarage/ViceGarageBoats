#include "tables.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstring>

#include "boats.h"
#include "game.h"
#include "marinas.h"
#include "pictures.h"
#include "property_rules.h"
#include "owned.h"
#include "rows.h"
#include "vouched.h"
#include "host.h"
#include "where.h"

// How it works: as ViceGarage's lots, a marina is a row in four of the game's tables, made from a garage the game has. What differs is what
// goes in: every vehicle of the game has a list of the slots it fits in. A boat's becomes our berths and nothing else, and no car gets
// those, so the game itself keeps boats out of garages and cars out of marinas.
namespace tables {
namespace {

using namespace rows;
using marinas::kAll;
using marinas::kBerths;
using marinas::kCount;
using marinas::Marina;

constexpr uint32_t kLikeItem = 0x72254FB4, kLikeAward = 0xB6A273E0, kLikePlace = 0x05ED16A9;  // a two-car garage
constexpr uint32_t kShownItem = 0x3CE76600, kShownPlace = 0x0F5C8469;                             // a garage the realty app sells
constexpr uint32_t kSlotItem = 0x87D55CDE;       // what holds the slots, in ours and in the game's two-car garages
constexpr uint32_t kLikeZone = 0x06242333;       // the copied garage's map area

struct Table { const char* name; where::Place global; uint32_t rows, count, stride, like; uint32_t Marina::*ours; int expect; bool inPlace; };
constexpr Table kTables[] = {{"items", where::kItems, 0x58, 0x60, 0x68, kLikeItem, &Marina::item, 27114, false},
                             {"price bundles", where::kPrices, 0x18, 0x20, 0x40, kLikeItem, &Marina::item, 26696, false},
                             {"awards", where::kAwards, 0x18, 0x20, 0x70, kLikeAward, &Marina::award, 2388, false},
                             {"places", where::kPlaceList, 0, 8, 0x90, kLikePlace, &Marina::place, 27, true}};
constexpr int kItems = 0, kPrices = 1, kAwards = 2, kPlaces = 3;

uint8_t* g_base;
uint8_t* g_rows[4];
uint8_t* g_placesWere;   // the places as they were before ours went in
uint8_t* g_placesOwn;    // and as we made them then: what is left of ours when another mod that put its own on top takes those off
uint16_t g_placesWereN[2];
rules::Settled g_settled[kPlaces];
char g_why[120] = "not looked yet";
SRWLOCK g_one = SRWLOCK_INIT;  // the thread that keeps the rows in and the game's own both add
struct Lock {
    Lock() { AcquireSRWLockExclusive(&g_one); }
    ~Lock() { ReleaseSRWLockExclusive(&g_one); }
};

uint8_t* holder(const Table& t) {
    uint8_t* h = g_base + where::rva(t.global);
    return t.inPlace || copy(&h, h, 8) ? h : nullptr;
}
bool ours(int i) {
    uint8_t *h = g_base ? holder(kTables[i]) : nullptr, *rows = nullptr;
    return g_rows[i] && h && copy(&rows, h + kTables[i].rows, 8) && rows == g_rows[i];
}
bool no(const char* table, const char* why) { return snprintf(g_why, sizeof(g_why), "the game's table of %s: %s", table, why), false; }

// Our keys instead of the copied garage's, also in the one-entry lists the row points to (copied, so the original stays).
void rekey(uint8_t* row, uint32_t stride, const Marina& m) {
    const rules::Swap keys[] = {{kLikeItem, m.item}, {kLikeAward, m.award}, {kLikePlace, m.place}, {kShownItem, m.item}, {kShownPlace, m.place}};
    constexpr int kKeys = sizeof(keys) / sizeof(keys[0]);
    rules::swapKeys(row, stride, keys, kKeys);
    for (uint32_t o = 8; o + 16 <= stride; o += 8) {
        const uint64_t p = at<uint64_t>(row + o);
        if (p < 0x10000 || (p & 7) || at<uint32_t>(row + o + 8) != 0x00010001) continue;
        uint8_t* c = memory(0x1000);
        if (!c) continue;
        if (copy(c, reinterpret_cast<void*>(p), 0x80) && rules::swapKeys(c, 0x10, keys, kKeys)) at<uint64_t>(row + o) = reinterpret_cast<uint64_t>(c);
        else release(c);
    }
}

// The marina's points: its berths in place of the copied garage's spots, the garage's other points moved along. A point is 0x40 bytes:
// name, area, +0x10 x y z x, +0x20 heading in radians, +0x24 kind.
uint8_t g_berthPoints[marinas::kCount][kBerths][0x40];  // see berthPoints
bool pointsOf(uint8_t* row, const Marina& m) {
    const uint16_t c = at<uint16_t>(row + 0x60);
    uint8_t old[16 * 0x40], zone[0x10];
    if (!c || c > 16 || !copy(old, reinterpret_cast<void*>(at<uint64_t>(row + 0x58)), size_t(c) * 0x40)) return false;
    const auto isSpot = [&](const uint8_t* p) { return *reinterpret_cast<const uint32_t*>(p) == rules::spotName(0) || *reinterpret_cast<const uint32_t*>(p) == rules::spotName(1); };
    const uint8_t* spot = nullptr;
    for (int i = c - 1; i >= 0; i--)
        if (isSpot(old + i * 0x40)) spot = old + i * 0x40;
    const rules::Swap toMarina{kLikeZone, m.area};
    if (!spot || at<uint16_t>(row + 0x50) != 1 || !copy(zone, at<void*>(row + 0x48), sizeof(zone)) || rules::swapKeys(zone, sizeof(zone), &toMarina, 1) != 1) return false;
    uint8_t* points = memory(size_t(m.count + c) * 0x40 + sizeof(zone));
    if (!points) return false;
    uint8_t* zoneAt = points + size_t(m.count + c) * 0x40;
    memcpy(zoneAt, zone, sizeof(zone));
    at<void*>(row + 0x48) = zoneAt;
    const auto put = [](uint8_t* p, float x, float y, float z) { at<float>(p + 0x10) = at<float>(p + 0x1C) = x, at<float>(p + 0x14) = y, at<float>(p + 0x18) = z; };
    float was[3];
    memcpy(was, spot + 0x10, sizeof(was));
    const auto berthPoint = [&](uint8_t* p, int i) {
        memcpy(p, spot, 0x40);
        at<uint32_t>(p) = marinas::berthName(marinas::slotOf(m, i));
        put(p, m.berths[i].x, m.berths[i].y, marinas::kWaterline);
        at<float>(p + 0x20) = m.berths[i].heading * 0.01745329252f;
    };
    for (int i = 0; i < m.count; i++) berthPoint(g_berthPoints[&m - marinas::kAll][i], i);
    int n = 0;
#ifndef VGB_BERTH_POINTS  // no parking points for the berths (the user, 2026-12-21): the game counts no spots in a marina and puts no boat out; moor.cpp does
    for (int i = 0; i < 0; i++) {
#else
    for (int i = 0; i < m.count; i++) {
#endif
        berthPoint(points + 0x40 * n++, i);
    }
    for (int i = 0; i < c; i++) {
        uint8_t* o = old + i * 0x40;
        if (isSpot(o)) continue;
        uint8_t* p = points + 0x40 * n++;
        memcpy(p, o, 0x40);
        const float x = at<float>(o + 0x10), y = at<float>(o + 0x14), z = at<float>(o + 0x18);
        if (x != 0 || y != 0) put(p, x - was[0] + m.at.x, y - was[1] + m.at.y, z - was[2] + m.at.z);
    }
    at<uint64_t>(row + 0x58) = reinterpret_cast<uint64_t>(points);
    at<uint32_t>(row + 0x60) = static_cast<uint32_t>(n | n << 16);
    if (uint32_t* picture = pictures::nameOf(static_cast<int>(&m - marinas::kAll))) at<void*>(row + 0x18) = picture, at<uint32_t>(row + 0x20) = 0x00010001;
    return true;
}

struct Slot { uint32_t name, one, any; };
struct PriceSlot { uint32_t hash, name, zero, one, rest[4]; };
struct List { void* at; uint16_t count, room; };
constexpr int kMostSlots = 512;
// Parq (vise-parq) adds car slots to the same list. It takes one with 20 or more for done, replaces a shorter one of items, and refuses one of
// prices with 5 to 19: the game's 2 and the berths would be 17, and the cars in its garages lost. So its 20 go in with the berths.
bool g_parq = false;
constexpr int kMostNames = marinas::kSlots + marinas::kCarSlots;
int slotNames(uint32_t* out) {
    int n = 0;
    for (int b = 0; b < marinas::kSlots; b++) out[n++] = marinas::berthName(b);
    for (int c = 0; g_parq && c < marinas::kCarSlots; c++) out[n++] = marinas::carSlotName(c);
    return n;
}

// The berths behind the slots the two-car garages have, whoever put those there. They mean nothing to a place without such points.
bool berthSlots(uint8_t* layout) {
    List l;
    if (!copy(&l, layout + 0x18, sizeof(l)) || !l.count || l.count > kMostSlots) return false;
    auto* s = reinterpret_cast<Slot*>(memory((size_t(l.count) + kMostNames) * sizeof(Slot)));
    if (!s || !copy(s, l.at, l.count * sizeof(Slot))) return release(s), false;
    int n = l.count;
    uint32_t names[kMostNames];
    for (int i = 0, m = slotNames(names); i < m; i++)
        if (std::none_of(s, s + n, [&](const Slot& a) { return a.name == names[i]; })) s[n++] = {names[i], 1, 0xFFFFFFFF};
    if (n == l.count) return release(s), true;  // a hot reload
    std::sort(s, s + n, [](const Slot& a, const Slot& b) { return a.name < b.name; });
    publish(layout + 0x18, layout + 0x20, s, n);
    return true;
}
bool berthPrices(uint8_t* row) {
    uint8_t head[0x30];
    List l{};
    if (!copy(head, at<void*>(row + 0x20), sizeof(head)) || at<uint32_t>(head) != kSlotItem || !copy(&l.at, head + 0x18, 8)) return false;
    const uint32_t had = at<uint32_t>(head + 0x10);
    if (had < 2 || had > kMostSlots) return false;
    uint8_t* entry = memory(0x30 + (size_t(had) + kMostNames) * sizeof(PriceSlot));
    if (!entry) return false;
    auto* s = reinterpret_cast<PriceSlot*>(entry + 0x30);
    if (!copy(s, l.at, had * sizeof(PriceSlot))) return release(entry), false;
    int n = static_cast<int>(had);
    uint32_t names[kMostNames];
    for (int i = 0, m = slotNames(names); i < m; i++)
        if (std::none_of(s, s + n, [&](const PriceSlot& a) { return a.name == names[i]; })) s[n++] = {names[i] ^ kSlotItem, names[i], 0, 1, {}};
    if (n == static_cast<int>(had)) return release(entry), true;
    std::sort(s, s + n, [](const PriceSlot& a, const PriceSlot& b) { return a.hash < b.hash; });
    memcpy(entry, head, sizeof(head));
    at<uint32_t>(entry + 0x10) = at<uint32_t>(entry + 0x14) = static_cast<uint32_t>(n);
    at<void*>(entry + 0x18) = s;
    at<void*>(row + 0x20) = entry;
    return true;
}

// What a boat fits in: the berths of its size and of the bigger ones. And for the moment it is handed out, the slot new vehicles arrive in as well.
constexpr int kInUse = sizeof(owned::kInUseSlots) / sizeof(owned::kInUseSlots[0]);
constexpr int kKinds = sizes::kCount + 1;  // of sizes: too big for any berth as well
struct Fits { uint32_t slots[kKinds][marinas::kSlots + kInUse]; int count[kKinds]; };
Fits* g_fits;
uint8_t* g_layouts[boats::kCount];
void fitIn(int kind) {
    const int s = static_cast<int>(boats::kKinds[kind].size());
    if (g_layouts[kind]) publish(g_layouts[kind] + 0x28, g_layouts[kind] + 0x30, g_fits->slots[s], g_fits->count[s]);
}
bool boatSlots(uint8_t* rows, int n) {
    if (!g_fits) {
        auto* f = reinterpret_cast<Fits*>(memory(sizeof(Fits)));  // the game keeps the address: it must outlive a reload of the mod
        if (!f) return false;
        for (int s = 0; s < kKinds; s++) {
            int& c = f->count[s] = 0;
            for (int b = sizes::kFirst[s]; b < kBerths; b++) f->slots[s][c++] = marinas::berthName(b);
            for (int b = kBerths; b < marinas::kSlots && s < sizes::kCount; b++) f->slots[s][c++] = marinas::berthName(b);
            for (const uint32_t u : owned::kInUseSlots) f->slots[s][c++] = u;  // not in a garage: hooks.cpp sees to that
            std::sort(f->slots[s], f->slots[s] + c);
        }
        g_fits = f;
    }
    int found = 0;
    for (int k = 0; k < boats::kCount; k++) {
        const int i = rules::find(rows, n, kTables[kItems].stride, boats::kKinds[k].item, 0).src;
        uint8_t* row = i < 0 ? nullptr : rows + size_t(i) * kTables[kItems].stride;
        uint8_t* layout = row ? at<uint8_t*>(row + 8) : nullptr;
        List l;
        if (!row || at<uint32_t>(row + 0x30) != boats::kKinds[k].model || !layout || !copy(&l, layout + 0x28, sizeof(l)) || !l.count || l.count > kMostSlots) continue;
        g_layouts[k] = layout, found++;
        fitIn(k);
    }
    if (found != boats::kCount) game::logf("only %d of %d kinds of boats are as expected", found, boats::kCount);
    return found > 0;
}

enum class When { settled, afterViceGarage, now };
bool add(int i, When when = When::settled) {
    const Table& t = kTables[i];
    uint8_t *h = holder(t), *rows = nullptr;
    uint16_t n[2] = {};
    const ULONGLONG now = GetTickCount64();
    const auto not_ = [&](const char* why) {
        if (i < kPlaces) g_settled[i].refused(now);
        return no(t.name, why);
    };
    if (!h || !copy(&rows, h + t.rows, 8) || !copy(n, h + t.count, 4) || !rows || !n[0]) return no(t.name, "not loaded");
    if (n[0] > 0xFFFF - kCount - 1) return not_("full");
    const bool vouched = i < kPlaces && vouched::byViceGarage(rows, n[0], t.stride);
    if (when == When::afterViceGarage && !vouched) return no(t.name, "without ViceGarage's rows so far");
    if (i < kPlaces && !vouched && when != When::now && !g_settled[i].ask(now, reinterpret_cast<uint64_t>(rows), n[0], t.expect)) return no(t.name, n[0] < t.expect ? "shorter than the game's own" : "still changing");
    const size_t bytes = size_t(n[0]) * t.stride;
    uint8_t* a = memory(bytes + (kCount + 1) * size_t(t.stride));
    if (!a) return not_("no memory");
    if (!copy(a, rows, bytes)) return release(a), not_("not readable");
    const rules::Place p = rules::find(a, n[0], t.stride, t.like, 0);
    if (!p.sorted || p.src < 0 || n[0] < t.expect) return release(a), not_(!p.sorted ? "not in order" : p.src < 0 ? "without the garage ours are made from" : "shorter than the game's own");
    if (i == kItems || i == kPrices) {
        const int g = rules::find(a, n[0], t.stride, kSlotItem, 0).src;
        uint8_t* row = g < 0 ? nullptr : a + size_t(g) * t.stride;
        if (!row || !(i == kPrices ? berthPrices(row) : berthSlots(at<uint8_t*>(row + 8)) && boatSlots(a, n[0]))) return release(a), not_("its garages or boats are not as expected");
    }
    uint8_t like[0x90], row[0x90];
    memcpy(like, a + size_t(p.src) * t.stride, t.stride);
    if (t.inPlace) {  // what the realty app shows of a place, from a garage it sells
        const int from = rules::find(a, n[0], t.stride, kShownPlace, 0).src;
        if (from < 0) return release(a), not_("without the garage on sale ours are made from");
        memcpy(like + 0x10, a + size_t(from) * t.stride + 0x10, 0x38);
    }
    int m = n[0];
    for (const Marina& marina : kAll) {
        const rules::Place q = rules::find(a, m, t.stride, t.like, marina.*t.ours);
        if (q.present) continue;
        memcpy(row, like, t.stride);
        rekey(row, t.stride, marina);
        if (t.inPlace) at<uint32_t>(row + 0x38) = at<uint32_t>(row + 0x3C) = marina.region;  // its part of the map
        if (t.inPlace && !pointsOf(row, marina)) return release(a), not_("its garage is not as expected");
        rules::insert(a, m++, t.stride, q.at, row);
    }
    if (t.inPlace && m != n[0]) {
        g_placesWere = rows, g_placesOwn = a;
        memcpy(g_placesWereN, n, 4);
    }
    // The rows of another mod that came after ours hold ours too: then only the price row of the slots can be new.
    if (m == n[0] && i != kPrices) return release(a), g_rows[i] = rows, true;
    g_rows[i] = a;
    publish(h + t.rows, h + t.count, a, m);
    return true;
}

}  // namespace

bool keep(uint8_t* gameBase, bool afterViceGarage) {
    const Lock lock;
    g_base = gameBase;
    bool all = true;
    for (int i = 0; i < kPlaces; i++)
        if (!ours(i) && !add(i, afterViceGarage ? When::afterViceGarage : When::settled)) all = false;
    return all;
}
const char* whyNot() { return g_why; }
const void* berthPoints(int marina) { return *reinterpret_cast<const uint32_t*>(g_berthPoints[marina][0]) ? g_berthPoints[marina] : nullptr; }
bool loaded(uint8_t* gameBase) {
    g_base = gameBase;
    uint8_t *h = holder(kTables[kItems]), *rows = nullptr;
    return h && copy(&rows, h + kTables[kItems].rows, 8) && rows;
}
bool has(uint8_t* gameBase, uint32_t item) {
    g_base = gameBase;
    for (int i : {kItems, kPrices}) {
        const Table& t = kTables[i];
        uint8_t *h = holder(t), *rows = nullptr;
        uint16_t n = 0;
        if (!h || !copy(&rows, h + t.rows, 8) || !copy(&n, h + t.count, 2) || !rows) return false;
        int lo = 0, hi = n;  // sorted by key
        uint32_t key = 0;
        while (lo < hi) {
            const int mid = (lo + hi) / 2;
            if (!copy(&key, rows + size_t(mid) * t.stride, 4)) return false;
            if (key < item) lo = mid + 1; else hi = mid;
        }
        if (lo >= n || !copy(&key, rows + size_t(lo) * t.stride, 4) || key != item) return false;
    }
    return true;
}

void makeSure() {
    const Lock lock;
    if (!g_base) g_base = host::gameBase();
    bool late = false, all = true;
    for (int i = 0; i < kPlaces; i++)
        if (!ours(i)) late = true, all &= add(i, When::now);
    static int said = -1;  // it is asked several times for one save
    if (const int what = !all ? 2 : late; what != said) said = what, game::logf(!all ? "a save is read without the marinas: %s" : late ? "the marinas went in just before the save was read" : "the marinas were in before the save was read", whyNot());
}

void withParq() { g_parq = true; }
bool placesIn() { return ours(kPlaces); }
// Another mod that stops, as ViceGarage when it is loaded anew, puts the game's own places back, and ours are gone with its (B-008). So the script looks now
// and then. Never while the game is without its places.
static std::atomic<bool> g_freed{false};
void freePlaces() {
    {
        const Lock lock;
        g_freed = true;
    }
    takePlacesOut();
}
void keepPlaces() {
    static ULONGLONG next = 0;
    if (const ULONGLONG now = GetTickCount64(); now < next || g_freed || ours(kPlaces)) return;
    else next = now + 100;
    const Lock lock;
    uint16_t before = 0, after = 0;
    const uint8_t* n = g_base + where::rva(kTables[kPlaces].global) + 8;
    if (g_freed || !copy(&before, n, 2) || !add(kPlaces) || !copy(&after, n, 2)) return;
    if (after != before) game::logf("another mod took the marinas' places out: they are in again, %d rows instead of %d", after, before);
}
void addPlaces() {
    const Lock lock;
    g_freed = false;
    if (g_base && !ours(kPlaces)) add(kPlaces);
}
void takePlacesOut() {  // the game's own back, so it only ever frees its own memory
    const Lock lock;
    uint8_t *h = g_base + where::rva(kTables[kPlaces].global), *rows = nullptr;
    if (!g_placesWere || !copy(&rows, h, 8) || (rows != g_rows[kPlaces] && rows != g_placesOwn)) return;
    LONG n;
    memcpy(&n, g_placesWereN, 4);
    InterlockedExchange(&at<LONG>(h + 8), n);  // the shorter count first
    InterlockedExchange64(&at<LONG64>(h), reinterpret_cast<LONG64>(g_placesWere));
    g_placesWere = nullptr;
}

}  // namespace tables
