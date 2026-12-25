// The game's own mod items on a boat: what a vehicle carries (paint, parts), which slot an item goes in, putting one on. The car mod shops
// use the same calls (seen 2026-12-21, docs/traces/2026-12-21_boatshop): a boat takes a car's paint this way.
#pragma once
#include <cstdint>

#include "game_calls.h"

namespace mods {

constexpr int kMost = 192;  // a boat has 140 slots
struct On { uint32_t slot[kMost], item[kMost]; int n = 0; };

// What the vehicle carries now, each item with its slot. False when the game didn't say.
bool on(const calls::Handle& v, On& out);
uint32_t slotOf(uint32_t item);  // 0: none
void set(On& o, uint32_t slot, uint32_t item);  // in that list, in place of what is in the slot; 0: nothing there
// The vehicle gets these items and no others: first what goes comes off, then the new ones go on, as the car mod shops do it (with the old
// item still on, both are, and either may show). Once a frame for a vehicle: what on() says is not up to date until the next. True: it had them.
bool become(const calls::Handle& v, const On& want);  // true: it was so already. Else to be asked again some frames later, until it is
void add(On& o, uint32_t slot, uint32_t item);  // in that list, beside what is in the slot
uint32_t in(const On& o, uint32_t slot);  // the item in that slot, 0 none
bool has(const On& o, uint32_t item);
void remove(const calls::Handle& v, uint32_t item);
void drop(const calls::Handle& v, uint32_t slot);  // what the vehicle has in that slot comes off

// Dirt is two things: an item in a slot of its own (streaks and wear), and how dirty the vehicle has got, 0 to 1. The car mod shops take both
// off when a car drives in (seen 2026-12-22).
constexpr uint32_t kDirtSlot = 0x18824E6B;
bool dirty(const calls::Handle& v);  // as far as one can see
void wash(const calls::Handle& v);

}  // namespace mods
