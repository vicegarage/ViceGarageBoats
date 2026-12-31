#include "gifts.h"

#include <windows.h>

#include <atomic>

#include "game.h"
#include "game_calls.h"
#include "pay_rules.h"
#include "where.h"
#include "rows.h"

namespace gifts {
namespace {

using calls::s32;

// The type records the requests have to point to, found by their ids. They are near the start of a block that some of the game's objects point to.
struct Type { uint64_t head, id, next, found; int n; };
Type g_types[] = {{0xC023ull, 0xC2C570759322BA5Bull, 0x00000C0710865695ull, 0, 0},
                  {0x101ull, 0xB28E5FA5CA551F78ull, 0x00000B122CCB9152ull, 0, 0},
                  {0x1C1ull, 0x9D558BEDBAF47087ull, 0x000009CC2D08FD21ull, 0, 0},
                  {0x18004Bull, 0x9B813A27962797A4ull, 0x000009AAE9C2FAE6ull, 0, 0},
                  {0x2013ull, 0xFD5A4E5D749BD6E3ull, 0x00000F9E30C4C911ull, 0, 0},
                  {0x81ull, 0x3F824810DFF909EBull, 0x0000040901B2FD46ull, 0, 0},
                  {0x8023ull, 0x23D1470118D0F6ADull, 0x0000024429203754ull, 0, 0},
                  {0x161ull, 0xEF1C886300B87CD0ull, 0x00000EC85E4F4724ull, 0, 0}};

std::atomic<bool> g_searched{false};
void searchRange(const uint64_t* p, const uint64_t* e) {
    __try {
        for (; p + 4 <= e; p++)
            for (Type& t : g_types)
                if (p[2] == t.id && p[3] == t.next && p[1] == t.head && !p[0]) t.found = reinterpret_cast<uint64_t>(p), t.n++;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
void searchFrom(uint8_t* a, uint8_t* end) {
    for (Type& t : g_types) t.found = 0, t.n = 0;
    MEMORY_BASIC_INFORMATION m;
    while (a < end && VirtualQuery(a, &m, sizeof(m)) == sizeof(m)) {
        uint8_t* next = static_cast<uint8_t*>(m.BaseAddress) + m.RegionSize;
        if (m.State == MEM_COMMIT && m.Type != MEM_IMAGE && m.Protect == PAGE_READWRITE)
            searchRange(reinterpret_cast<uint64_t*>(a), reinterpret_cast<uint64_t*>(next < end ? next : end));
        if (next <= a) break;
        a = next;
    }
}
bool allFound() {
    for (const Type& t : g_types)
        if (t.n != 1) return false;
    return true;
}
bool searchBlock() {
    uint8_t* block = nullptr;
    if (!rows::copy(&block, host::gameBase() + where::rva(where::kTypes) + 0x50, sizeof(block)) || !block || reinterpret_cast<uint64_t>(block) & 7) return false;
    searchFrom(block, block + 0x400000);
    return allFound();
}
DWORD WINAPI search(void* module) {  // all of the game's memory: some 20 seconds, not on the game's thread
    searchFrom(nullptr, reinterpret_cast<uint8_t*>(0x7FFFFFFF0000));
    g_searched = true;
    FreeLibraryAndExitThread(static_cast<HMODULE>(module), 0);
}
// Each found record still holds its ids: after another save is loaded they can be elsewhere (seen 2026-12-21: every payment then failed, status 0).
bool stillThere() {
    for (const Type& t : g_types) {
        uint64_t q[4];
        if (!t.found || !rows::copy(q, reinterpret_cast<const uint8_t*>(t.found), sizeof(q)) || q[0] || q[1] != t.head || q[2] != t.id || q[3] != t.next) return false;
    }
    return true;
}
int statusOf(uint32_t inventory, uint64_t token) { return static_cast<int>(host::native(0x370F26D5ED02CF31ull, {s32(inventory), token})); }

}  // namespace

bool ready() {
    static bool asked = false;
    if (g_searched && allFound() && !stillThere()) {
        game::logf("the type records are not where they were: looking again");
        g_searched = false, asked = false;
    }
    if (!asked && !g_searched) {
        const ULONGLONG from = GetTickCount64();
        g_searched = searchBlock();
        game::logf(g_searched ? "the type records found in %llu ms" : "the type records are not where they were expected (%llu ms): looking everywhere", GetTickCount64() - from);
    }
    if (!asked && !g_searched) {
        HMODULE h = nullptr;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&search), &h)) return false;
        const HANDLE t = CreateThread(nullptr, 0, search, h, 0, nullptr);
        if (!t) return FreeLibrary(h), false;
        CloseHandle(t), asked = true;
    }
    while (!g_searched) host::wait(0);
    if (!allFound()) return game::logf("nothing can be given or moved: type records found %d, %d, %d, %d, %d, %d, %d and %d times", g_types[0].n, g_types[1].n, g_types[2].n, g_types[3].n, g_types[4].n, g_types[5].n, g_types[6].n, g_types[7].n), false;
    return true;
}

bool give(uint32_t award, bool (*there)(void*), void* self) {
    if (!ready()) return false;
    alignas(16) static uint8_t request[0x80], info[0x80];
    memset(request, 0, sizeof(request)), memset(info, 0, sizeof(info));
    constexpr uint32_t kReason = 0xC53CD33B;
    rows::at<uint64_t>(request) = g_types[0].found;
    rows::at<uint32_t>(request + 0x08) = kReason;
    rows::at<uint32_t>(request + 0x10) = 0x0537AEB1;
    rows::at<uint32_t>(request + 0x14) = award;
    rows::at<uint64_t>(info) = g_types[1].found;
    const uint64_t batch = host::native(0x63DA4F4BDF9233AAull, {s32(calls::kOwnerA), s32(kReason), s32(0xFFFFFFFF)});
    host::native(0x3478D513180FEE2Full, {batch, reinterpret_cast<uint64_t>(request)});
    host::native(0xDBEAF62AAB3C57DDull, {batch, reinterpret_cast<uint64_t>(info)});
    const uint64_t token = host::native(0x0F6ED769F4BE5742ull, {batch});
    int status = 0;
    for (const ULONGLONG end = GetTickCount64() + 5000; GetTickCount64() < end && !there(self); host::wait(0))
        if (const int s = statusOf(calls::kOwnerA, token)) status = s;
    if (there(self)) return true;
    game::logf("award %08X did not arrive: status %d", award, status);
    return false;
}

// One of the game's lists: what it is, how many there are, how big each is, then what each is and the things themselves.
uint32_t* listOf(uint32_t* to, const Type& of, uint32_t count) {
    const uint64_t what = reinterpret_cast<uint64_t>(host::gameBase()) + where::rva(where::kListType);
    memcpy(to, &what, 8);
    to[2] = to[3] = count, to[4] = 0x10, to[5] = 0;
    memcpy(to + 6, &of.head, 8), memcpy(to + 8, &of.found, 8);
    return to + 10;
}

// What the player pays with: cash, out of any of these stacks.
uint64_t cashFrom(const owned::Money& money) {
    alignas(16) static uint32_t pay[16], from[16 + 4 * 16];
    memset(pay, 0, sizeof(pay)), memset(from, 0, sizeof(from));
    uint32_t* s = listOf(from, g_types[5], money.count);
    for (int i = 0; i < money.count; i++, s += 4) s[0] = 0x80000000, s[2] = money.stacks[i].idLo, s[3] = money.stacks[i].idHi;
    uint32_t* p = listOf(pay, g_types[4], 1);
    const uint64_t stacks = reinterpret_cast<uint64_t>(from);
    p[0] = 0x7C407083, memcpy(p + 2, &stacks, 8);
    return reinterpret_cast<uint64_t>(pay);
}

// Above the bank's limit of the story chapter the game refuses each payment that would leave it above (status 6; $900 at $92,000 with a limit of some
// $86,500, measured 2026-12-25), and selling a car or a boat goes past it. Then what is not needed is set aside for that moment and put back.
constexpr int kRefused = 6;
void addCash(int64_t dollars) { host::native(0x5649534543415331ull, {0x545AA73A, static_cast<uint64_t>(dollars)}); }  // VISE::_ADD_CASH: signed, 64 bits
template <class Pay> int payFrom(const owned::Money& money, uint32_t dollars, Pay pay) {
    const int status = pay();
    if (status != kRefused || money.dollars <= uint64_t(dollars) + 1) return status;
    const int64_t aside = static_cast<int64_t>(money.dollars - dollars - 1);  // a dollar stays: an empty stack could go
    addCash(-aside);
    const int again = pay();
    addCash(aside);
    game::logf("the game refused $%u with $%llu in the bank (above its limit?): once more with the rest set aside: status %d", dollars, static_cast<unsigned long long>(money.dollars), again);
    return again;
}

constexpr ULONGLONG kAnswer = 20000;  // ms for the answer to a payment. One given up too early still goes through: the money gone, and nothing for it
bool buy(uint32_t inventory, const owned::Money& money, uint32_t item, uint32_t dollars, uint32_t parentLo, uint32_t parentHi, uint32_t slot) {
    if (!ready()) return false;
    alignas(16) static uint32_t m[64];
    memset(m, 0, sizeof(m));
    memcpy(m, &g_types[3].found, 8);
    m[2] = 0x05A6C39D, m[4] = 0xE6657B17, m[5] = item, m[6] = 0x80000000, m[8] = parentLo, m[9] = parentHi, m[10] = slot, m[11] = 1;
    m[12] = 0xC96FEC6B, m[13] = 0xFFFFFFFF;  // the price for buying it
    const uint64_t cash = cashFrom(money);
    memcpy(m + 16, &cash, 8);
    const int status = payFrom(money, dollars, [&] {
        const uint64_t token = host::native(0x33A0BCDC3D828DE9ull, {s32(inventory), reinterpret_cast<uint64_t>(m)});
        int is = 1;
        for (const ULONGLONG end = GetTickCount64() + kAnswer; GetTickCount64() < end && (is = statusOf(inventory, token)) == 1;) host::wait(0);
        return is;
    });
    if (status != 5) game::logf("%08X could not be bought: status %d", item, status);
    return status == 5;
}

bool spend(uint32_t inventory, const owned::Money& money, uint32_t dollars) {
    if (!ready()) return false;
    alignas(16) static uint32_t m[32];
    memset(m, 0, sizeof(m));
    memcpy(m, &g_types[6].found, 8);
    m[2] = 0x73988B76, m[4] = 0x69E6CD7E, m[5] = 0xB302BB03, m[6] = dollars, m[7] = 0x039094F0;  // as the game takes the fee for a delivery
    const uint64_t cash = cashFrom(money);
    memcpy(m + 8, &cash, 8);
    const int status = payFrom(money, dollars, [&] {
        const uint64_t token = host::native(0xC18C6FA3D796192Aull, {s32(inventory), reinterpret_cast<uint64_t>(m)});
        int is = 1;
        for (const ULONGLONG end = GetTickCount64() + kAnswer; GetTickCount64() < end && (is = statusOf(inventory, token)) == 1;) host::wait(0);
        return is;
    });
    if (status != 5) game::logf("$%u could not be taken: status %d", dollars, status);
    return status == 5;
}

// Recorded when the game's shop bought a Mule (2026-12-22): one batch takes the item out and pays the game's own price for it. 545AA73A, the last word:
// into the bank. With 0 it goes into the wallet, up to its $20,000 (B-117); there is no way without a payment, the game refuses all others (status 6).
// The type record must be this one: with the award's the game stops.
bool sellOff(uint32_t inventory, const owned::Vehicle& v) {
    if (!ready()) return false;
    alignas(16) static uint32_t m[64], info[32];
    memset(m, 0, sizeof(m)), memset(info, 0, sizeof(info));
    constexpr uint32_t kReason = 0x644AFCBE;
    memcpy(m, &g_types[7].found, 8), memcpy(info, &g_types[1].found, 8);
    m[2] = kReason, m[4] = 0x74B31BE3, m[5] = 0x80000000, m[7] = v.idLo, m[8] = v.idHi, m[9] = v.key, m[10] = 1, m[11] = 0xB5A20449, m[12] = 0x545AA73A;
    const uint64_t batch = host::native(0x63DA4F4BDF9233AAull, {s32(inventory), s32(kReason), s32(0xFFFFFFFF)});
    host::native(0x3478D513180FEE2Full, {batch, reinterpret_cast<uint64_t>(m)});
    host::native(0xDBEAF62AAB3C57DDull, {batch, reinterpret_cast<uint64_t>(info)});
    const uint64_t token = host::native(0x0F6ED769F4BE5742ull, {batch});
    int status = 1;
    for (const ULONGLONG end = GetTickCount64() + kAnswer; GetTickCount64() < end && (status = statusOf(inventory, token)) == 1;) host::wait(0);
    if (status != 5) game::logf("%08X could not be taken out of the records: status %d", v.key, status);
    return status == 5;
}
namespace {
struct TheBank {
    uint8_t* base;
    pay_rules::Held held() {
        owned::Money m;
        const bool found = owned::money(base, m);
        return {found, m.count, m.dollars};
    }
    void add(int64_t dollars) { addCash(dollars); }
    int64_t credit(int64_t dollars) { return static_cast<int64_t>(host::native(0x56495345424B4352ull, {static_cast<uint64_t>(dollars)})); }  // VISE::_BANK_CREDIT
    bool reaches(uint64_t dollars) {
        for (const ULONGLONG end = GetTickCount64() + 5000; held().dollars < dollars; host::wait(0))
            if (GetTickCount64() >= end) return false;
        return true;
    }
};
}  // namespace
bool canPay(const owned::Money& m) {
    const pay_rules::Held h{true, m.count, m.dollars};
    return pay_rules::open(h, h.stacks ? 0 : static_cast<int64_t>(host::native(0x56495345424B524Dull, {})));  // VISE::_BANK_ROOM
}
bool pay(uint8_t* base, uint32_t dollars) {
    TheBank bank{base};
    const pay_rules::Held was = bank.held();
    const bool paid = pay_rules::pay(bank, dollars);
    game::logf("$%u %s: the bank had $%llu in %d stacks, now $%llu", dollars, paid ? "paid" : "could NOT be paid", static_cast<unsigned long long>(was.dollars), was.stacks,
               static_cast<unsigned long long>(bank.held().dollars));
    return paid;
}
bool settle(uint8_t* base, uint64_t was, uint32_t full, uint32_t dollars) {
    TheBank bank{base};
    const bool right = pay_rules::settle(bank, was, full, dollars);
    game::logf("$%u %s: the bank had $%llu, the game paid $%u, now $%llu", dollars, right ? "paid" : "NOT seen in the bank", static_cast<unsigned long long>(was), full,
               static_cast<unsigned long long>(bank.held().dollars));
    return right;
}

bool move(uint32_t inventory, uint32_t itemLo, uint32_t itemHi, uint32_t parentLo, uint32_t parentHi, uint32_t slot) {
    if (!ready()) return false;
    alignas(16) static uint32_t m[64];
    memset(m, 0, sizeof(m));
    memcpy(m, &g_types[2].found, 8);
    m[2] = 0xDFADCFB3, m[4] = 0x74B31BE3, m[5] = 0x80000000, m[7] = itemLo, m[8] = itemHi, m[9] = 0x80000000, m[11] = parentLo, m[12] = parentHi, m[13] = slot, m[14] = 1;
    const uint64_t token = host::native(0x6B17F62D4AAF7658ull, {s32(inventory), reinterpret_cast<uint64_t>(m)});
    int status = 1;
    for (const ULONGLONG end = GetTickCount64() + 5000; GetTickCount64() < end && (status = statusOf(inventory, token)) == 1;) host::wait(0);
    if (status != 5) game::logf("a vehicle could not be moved: status %d", status);
    return status == 5;
}

}  // namespace gifts
