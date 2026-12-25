#include "listing.h"

#include "boat_rules.h"
#include "boats.h"
#include "game.h"
#include "marinas.h"
#include "property_rules.h"
#include "rows.h"
#include "sale.h"
#include "vouched.h"
#include "where.h"

namespace listing {
namespace {

using namespace rows;
using marinas::kAll;
using marinas::kCount;

struct Table {
    const char* name;
    where::Place global;
    uint32_t rows, count, stride;
    bool price, texts;
    uint8_t* mine;
    const char* said;
    rules::Settled settled;
};
Table g_tables[] = {{"prices", where::kPrices, 0x30, 0x38, 0x28, true, false, nullptr, nullptr, {}},
                    {"price groups", where::kPrices, 0x90, 0x98, 0x20, false, false, nullptr, nullptr, {}},
                    {"texts", where::kItems, 0x110, 0x118, 0x30, false, true, nullptr, nullptr, {}}};
constexpr uint8_t kForSale = 0x0F, kSeen = 2 | 4;  // what the game's own garages have; unlocked and visible

uint8_t* g_base;
uint32_t* g_dollars[kCount];

// A price row points at +0x18 to its one entry: {buy, ... +0x10 costs {list, count}}, with one cost: {cash, dollars}.
constexpr uint32_t kNoPrice = 8500;  // for a boat without one
constexpr uint32_t kBuy = 0xC96FEC6B, kCash = 0x7C407083;
bool readCost(uint8_t* row, uint8_t* entry, uint8_t*& cost, uint32_t (&was)[2]) {
    return at<uint16_t>(row + 0x20) == 1 && copy(entry, at<void*>(row + 0x18), 0x20) && at<uint32_t>(entry) == kBuy && at<uint16_t>(entry + 0x18) == 1 &&
           copy(was, cost = at<uint8_t*>(entry + 0x10), 8) && was[0] == kCash;
}
bool ownCost(uint8_t* row, uint32_t*& dollars, uint32_t first) {
    uint8_t* e = memory(0x40);
    if (!e) return false;
    uint8_t* cost = nullptr;
    uint32_t was[2];
    if (!readCost(row, e, cost, was)) return release(e), false;
    at<uint32_t>(e + 0x20) = kCash;
    at<uint32_t>(e + 0x24) = dollars ? *dollars : first;  // the tables read anew: the price stays
    at<void*>(e + 0x10) = e + 0x20;
    at<void*>(row + 0x18) = e;
    dollars = &at<uint32_t>(e + 0x24);
    return true;
}

// A text row points at +0x10 to its three entries: {kind, +0x08 texts {list, count}}. One of them is the name.
constexpr uint32_t kName = 0x1E32A1BB;
bool ownName(uint8_t* row, int marina) {
    uint8_t* e = at<uint16_t>(row + 0x18) == 3 ? memory(0x50) : nullptr;
    if (!e) return false;
    if (copy(e, at<void*>(row + 0x10), 3 * 0x18))
        for (int i = 0; i < 3; i++)
            if (uint8_t* x = e + i * 0x18; at<uint32_t>(x) == kName && at<uint16_t>(x + 0x10) == 1) {
                at<uint32_t>(e + 0x48) = kAll[marina].place;
                at<void*>(x + 8) = e + 0x48;
                at<void*>(row + 0x10) = e;
                return true;
            }
    return release(e), false;
}

// Null when our rows are in, otherwise why not.
const char* addTo(Table& t) {
    uint8_t *h = nullptr, *list = nullptr;
    uint16_t n[2] = {};
    if (!copy(&h, g_base + where::rva(t.global), 8) || !h || !copy(&list, h + t.rows, 8) || !copy(n, h + t.count, 4) || !list || !n[0]) return "not loaded";
    if (list == t.mine) return nullptr;
    const ULONGLONG now = GetTickCount64();
    if (!vouched::byViceGarage(list, n[0], t.stride) && !t.settled.ask(now, reinterpret_cast<uint64_t>(list), n[0], 0)) return "still changing";
    const auto no = [&](const char* why) { return t.settled.refused(now), why; };
    constexpr int kMore = kCount + static_cast<int>(sizeof(boats::kKinds) / sizeof(boats::kKinds[0]));
    if (n[0] > 0xFFFF - kMore) return no("full");
    uint8_t* a = memory((size_t(n[0]) + kMore) * t.stride);
    if (!a) return no("no memory");
    const char* why = copy(a, list, size_t(n[0]) * t.stride) ? nullptr : "not readable";
    int m = n[0];
    for (int marina = 0; marina < kCount && !why; marina++) {
        const rules::Place p = rules::find(a, m, t.stride, kLikeItem, kAll[marina].item);
        uint8_t row[0x30];
        if (p.present) {  // a hot reload: the older copy put it in
            uint8_t entry[0x20], *cost = nullptr;
            uint32_t was[2];
            const int i = rules::find(a, m, t.stride, kAll[marina].item, kAll[marina].item).src;
            if (t.price && readCost(a + size_t(i) * t.stride, entry, cost, was)) g_dollars[marina] = reinterpret_cast<uint32_t*>(cost + 4);
            continue;
        }
        if (!p.sorted || p.src < 0) {
            why = p.sorted ? "without the garage ours are made from" : "not in order";
            break;
        }
        memcpy(row, a + size_t(p.src) * t.stride, t.stride);
        const rules::Swap keys[] = {{kLikeItem, kAll[marina].item}, {kLikePlace, kAll[marina].place}};
        rules::swapKeys(row, t.stride, keys, 2);
        if (t.price && !ownCost(row, g_dollars[marina], kAll[marina].dollars)) why = "its prices are not as expected";
        else if (t.texts && !ownName(row, marina)) why = "its texts are not as expected";
        else rules::insert(a, m++, t.stride, p.at, row);
    }
    // Two of the boats have no price in the game. They get a row with one.
    for (const boats::Kind& k : boats::kKinds) {
        if (t.texts || why) break;
        if (!k.keeps) continue;
        const rules::Place p = rules::find(a, m, t.stride, kLikeItem, k.item);
        if (p.present) continue;
        if (!p.sorted || p.src < 0) {
            why = "not in order";
            break;
        }
        uint8_t row[0x30];
        memcpy(row, a + size_t(p.src) * t.stride, t.stride);
        const rules::Swap key[] = {{kLikeItem, k.item}};
        rules::swapKeys(row, t.stride, key, 1);
        uint32_t* own = nullptr;
        if (t.price && !ownCost(row, own, kNoPrice)) why = "its prices are not as expected";
        if (!why) rules::insert(a, m++, t.stride, p.at, row);
    }
    if (why) return release(a), no(why);
    if (m == n[0]) return release(a), t.mine = list, nullptr;
    t.mine = a;
    publish(h + t.rows, h + t.count, a, m);
    return nullptr;
}

uint8_t* flagOf(uint32_t item) {  // open addressing, the next one when taken
    uint8_t *o = nullptr, *list = nullptr, *flag = nullptr;
    uint32_t room = 0, key = 0;
    if (!g_base || !copy(&o, g_base + where::rva(where::kUnlocks), 8) || !o || !copy(&room, o, 4) || !copy(&list, o + 8, 8) || !list || !room || (room & (room - 1))) return nullptr;
    for (uint32_t i = item & (room - 1), n = 0; n < room; i = (i + 1) & (room - 1), n++) {
        if (!copy(&key, list + size_t(i) * 16, 4) || !key) return nullptr;
        if (key == item) return copy(&flag, list + size_t(i) * 16 + 8, 8) ? flag : nullptr;
    }
    return nullptr;
}

}  // namespace

bool add(uint8_t* gameBase) {
    g_base = gameBase;
    bool all = true;
    for (Table& t : g_tables) {
        const char* why = addTo(t);
        if (!why) t.said = nullptr;
        else {
            all = false;
            if (why != t.said && strcmp(why, "not loaded") && strcmp(why, "still changing")) game::logf("the marinas can't be sold for now: the game's table of %s can't be used: %s", t.name, why);
            if (strcmp(why, "not loaded") && strcmp(why, "still changing")) t.said = why;
        }
    }
    return all;
}

bool setPrice(int marina, uint32_t dollars) {
    if (!g_dollars[marina]) return false;
    if (*g_dollars[marina] == dollars) return true;
    InterlockedExchange(reinterpret_cast<volatile LONG*>(g_dollars[marina]), static_cast<LONG>(dollars));
    return true;
}

// Where a price of a boat is. Its row has entries of 0x30 bytes {for what, ... +0x10 costs {list, count}}, one of them for buying. The game's sale
// prices are a second list of the same kind (read 2026-12-24).
uint32_t* costOf(uint32_t item, uint32_t rows, uint32_t rowCount, uint32_t what) {
    uint8_t *h = nullptr, *list = nullptr, *entries = nullptr;
    uint16_t n = 0, count = 0;
    const Table& t = g_tables[0];
    if (!g_base || !copy(&h, g_base + where::rva(t.global), 8) || !h || !copy(&list, h + rows, 8) || !copy(&n, h + rowCount, 2) || !list) return nullptr;
    int lo = 0, hi = n;
    uint32_t key = 0;
    while (lo < hi) {
        const int mid = (lo + hi) / 2;
        if (!copy(&key, list + size_t(mid) * t.stride, 4)) return nullptr;
        if (key < item) lo = mid + 1;
        else hi = mid;
    }
    const uint8_t* row = list + size_t(lo) * t.stride;
    if (lo == n || !copy(&key, row, 4) || key != item || !copy(&entries, row + 0x18, 8) || !copy(&count, row + 0x20, 2) || !entries || count > 8) return nullptr;
    for (int i = 0; i < count; i++) {
        uint8_t e[0x20];
        uint32_t cost[2];
        if (!copy(e, entries + i * 0x30, sizeof(e))) return nullptr;
        if (at<uint32_t>(e) == what && at<uint16_t>(e + 0x18) == 1 && copy(cost, at<void*>(e + 0x10), 8) && cost[0] == kCash) return at<uint32_t*>(e + 0x10) + 1;
    }
    return nullptr;
}
uint32_t* priceOf(uint32_t item) { return costOf(item, g_tables[0].rows, g_tables[0].count, kBuy); }
bool sale(uint32_t item, bool registered, uint32_t& dollars) {
    const uint32_t* p = costOf(item, 0x60, 0x68, registered ? 0xB5A20449 : 0xF6F67907);  // the second: what the Pay 'n' Spray pays for a stolen car
    return p && copy(&dollars, p, 4) && dollars;
}
bool price(uint32_t item, uint32_t& dollars) {
    const uint32_t* p = priceOf(item);
    return p && copy(&dollars, p, 4);
}
#ifdef VGB_EDITOR
struct { uint32_t item, dollars; } g_own[64];
#endif
bool setPriceOf(uint32_t item, uint32_t dollars) {
    uint32_t* p = priceOf(item);
#ifdef VGB_EDITOR
    if (uint32_t was = 0; p && copy(&was, p, 4) && was != dollars)
        for (auto& o : g_own)
            if (!o.item || o.item == item) { o = {item, was}; break; }
#endif
    return p && copy(p, &dollars, 4);
}
bool ownPrice(uint32_t item, uint32_t& dollars) {
#ifdef VGB_EDITOR
    for (const auto& o : g_own)
        if (o.item == item) return dollars = o.dollars, true;
#endif
    return price(item, dollars);
}

int unlocked(int marina) {
    uint8_t f = 0;
    const uint8_t* flag = flagOf(kAll[marina].item);
    return !flag || !copy(&f, flag, 1) ? -1 : (f & kSeen) == kSeen;
}

boats::FlagRow rowFor(const uint8_t* list, uint32_t room, uint32_t count, uint32_t key) {
    __try {
        return boats::flagRow(list, room, count, key);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return {};
    }
}
// The game makes its table of flags once, from the items it has then. When ours came later, theirs go in here.
bool addFlag(int marina) {
    uint8_t *o = nullptr, *list = nullptr;
    uint32_t n[2] = {};
    const uint32_t key = kAll[marina].item;
    if (!g_base || !copy(&o, g_base + where::rva(where::kUnlocks), 8) || !o || !copy(n, o, 8) || !copy(&list, o + 8, 8) || !list || !n[0] || n[0] > 1u << 22) return false;
    const boats::FlagRow r = rowFor(list, n[0], n[1], key);
    if (r.there || r.at < 0) return r.there;
    static uint8_t* flags = memory(kCount);  // stays when the mod goes: the game goes on reading it
    if (!flags) return false;
    uint8_t* row = list + size_t(r.at) * 16;
    uint8_t* flag = flags + marina;
    if (!copy(row + 8, &flag, 8)) return false;
    InterlockedExchange(&at<LONG>(row), static_cast<LONG>(key));  // last: the key makes it a row
    InterlockedIncrement(&at<LONG>(o + 4));
    return true;
}
void unlock(int marina) {
    if (uint8_t* flag = flagOf(kAll[marina].item)) copy(flag, &kForSale, 1);
}

}  // namespace listing
