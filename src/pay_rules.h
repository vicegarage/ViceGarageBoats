// Paying the player for a boat, into the bank. No game calls here: Bank does them.
// The game drops the bank's money item when the bank is at $0, and VISE's _ADD_CASH only changes one that is there: a boat sold with an empty bank
// brought nothing (2026-12-28). So the first money goes in by the game's own booking (_BANK_CREDIT), which makes the item. That one books no more than
// fits under the story chapter's limit; the rest is added as always, past it.
#pragma once
#include <cstdint>

namespace pay_rules {

struct Held { bool found = false; int stacks = 0; uint64_t dollars = 0; };

// Whether money can be paid in: there is some already, or the game says there is room for it. room: _BANK_ROOM's answer, -1 when it has none.
constexpr bool open(const Held& h, int64_t room) { return h.found && (h.stacks > 0 || room > 0); }

// True when all of it is in the bank. Else what did arrive is taken out again.
// Bank: Held held(); void add(int64_t); int64_t credit(int64_t), what was booked; bool reaches(uint64_t), waits until so much is there.
template <class Bank> bool pay(Bank& bank, uint32_t dollars) {
    const Held was = bank.held();
    if (!was.found || !dollars) return false;
    int64_t booked = 0;
    if (!was.stacks) {
        booked = bank.credit(dollars);
        if (booked <= 0) return false;
    }
    if (!booked || bank.reaches(was.dollars + booked)) {
        if (booked < dollars) bank.add(dollars - booked);
        if (bank.reaches(was.dollars + dollars)) return true;
    }
    const Held now = bank.held();  // once more: it can have come at the last moment
    if (now.found && now.dollars >= was.dollars + dollars) return true;
    if (now.found && now.dollars > was.dollars) bank.add(-static_cast<int64_t>(now.dollars - was.dollars));
    return false;
}

// After the game's own sale of a registered boat, which pays the full price into the bank by itself: what the shop does not pay for (the repairs) is
// taken off, or what the game's price lacks is added. was: the bank before the sale. False when the game's money has not come: then nothing is changed.
template <class Bank> bool settle(Bank& bank, uint64_t was, uint32_t full, uint32_t get) {
    if (!bank.reaches(was + full)) return false;
    if (get < full) bank.add(-static_cast<int64_t>(full - get));
    return get <= full || pay(bank, get - full);
}

}  // namespace pay_rules
