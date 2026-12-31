// Upgrades for boats, made up (the user, 2026-12-21: the game has none for boats, so we make them, as the car mod shops have them for cars).
// Bought at Rub 'n' Tug Marine for a registered boat, kept per boat in a file of ours beside the settings, and put on the boat in the world
// whenever it is out. No game calls in the rules below.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "words.h"

namespace mods { struct On; }
namespace upgrades {

enum Kind : int { kEngine, kPropeller, kTurbo, kKinds };
struct Kinds { const char* name; int levels; const char* const* names; };

// Named and priced after the car mod shops' Performance pages (read at Whisler Motorsport with a '98 Stanier, 2026-12-22: Full Engine
// stock + stages 1-4, Transmission stock + levels 1-3, Induction stock, supercharger, turbo). A boat's propeller stands in for the gearbox.
inline constexpr const char* kEngineNames[] = {EN("Stock Engine"), EN("Engine Upgrade Stage 1"), EN("Engine Upgrade Stage 2"), EN("Engine Upgrade Stage 3"), EN("Engine Upgrade Stage 4")};
inline constexpr const char* kPropellerNames[] = {EN("Stock Propeller"), EN("Propeller Upgrade Level 1"), EN("Propeller Upgrade Level 2"), EN("Propeller Upgrade Level 3")};
inline constexpr const char* kTurboNames[] = {EN("Stock Induction"), EN("Supercharger Upgrade"), EN("Turbo Upgrade")};
inline constexpr Kinds kAll[kKinds] = {
    {EN("Engine"), 5, kEngineNames},
    {EN("Propeller"), 4, kPropellerNames},
    {EN("Induction"), 3, kTurboNames},
};

inline constexpr const char* kAbout[kKinds] = {EN("Adjust the torque and top speed."), EN("A propeller with more bite: a higher top speed."), EN("Forced air for the engine: more power.")};
// Dollars for each level: the car mod shops' prices for the same step (going back to stock costs $200 there too).
inline constexpr uint32_t kPrice[kKinds][5] = {{200, 900, 1800, 3600, 7200}, {200, 600, 1500, 3700, 0}, {200, 4800, 5400, 0, 0}};

struct Levels {
    uint8_t at[kKinds] = {};
    bool any() const {
        for (const uint8_t l : at)
            if (l) return true;
        return false;
    }
};

// What the levels do: the engine's power, times; and the top speed, in percent more.
struct Effect { float power, topSpeed; };
constexpr Effect effectOf(const Levels& l) {
    return {1.f + .10f * l.at[kEngine] + (l.at[kTurbo] == 2 ? .60f : l.at[kTurbo] ? .40f : 0.f), 4.f * l.at[kPropeller] + 2.f * l.at[kEngine] + 2.f * l.at[kTurbo]};
}

// What was bought for one boat at Rub 'n' Tug: the upgrade levels, and the game's mod items put on it (a paint is several, one per part
// of the hull; a part is one), each with the slot it goes in: a new one in a slot takes the place of the one there.
constexpr int kItems = 96;
constexpr uint32_t kNone = 1;  // as the item of a slot: nothing there (a part the boat came with, taken off)
// Things that lie about on a boat: several go in one of these slots together, those that do not stand in each other's place (gear.h).
constexpr bool several(uint32_t slot) { return slot == 0xAC89920D || slot == 0x232D2B5F || slot == 0xFF4FB4A6; }  // Deck Gear, Deck Extras, Roof Attachments
// The motors: a boat never goes without (the user, 2026-12-24).
constexpr uint32_t kLivery = 0x805D8F10;  // may always be taken off: the boat is then just its paint (the user, 2026-12-24)
constexpr bool needed(uint32_t slot) { return slot == 0xBE7E6E4D || slot == 0x1324C9DA; }  // Outboards, Engine
struct Mod { uint32_t slot, item; };
struct Boat {
    Levels up;
    Mod mod[kItems];
    int mods = 0;
    bool any() const { return up.any() || mods > 0; }
    bool put(uint32_t slot, uint32_t item) {  // false: no room
        for (int i = 0; i < mods; i++)
            if (mod[i].slot == slot) return mod[i].item = item, true;
        if (mods == kItems) return false;
        mod[mods++] = {slot, item};
        return true;
    }
    // One more in a slot that takes several. What it had there from the game must be in already: these are all there is in it.
    bool add(uint32_t slot, uint32_t item) {
        for (int i = 0; i < mods; i++)
            if (mod[i].slot == slot && (mod[i].item == item || mod[i].item == kNone)) return mod[i].item = item, true;
        if (mods == kItems) return false;
        mod[mods++] = {slot, item};
        return true;
    }
    void clear(uint32_t slot) {  // as if nothing had been bought for it
        int n = 0;
        for (int i = 0; i < mods; i++)
            if (mod[i].slot != slot) mod[n++] = mod[i];
        mods = n;
    }
    uint32_t in(uint32_t slot) const {  // the item in that slot, 0 none (the first, where it takes several)
        for (int i = 0; i < mods; i++)
            if (mod[i].slot == slot) return mod[i].item;
        return 0;
    }
};

// One line of the file: "look = engine propeller turbo [slot:item ...]", hex for the look and the mods. False: not such a line.
inline bool parse(const char* line, uint32_t& look, Boat& out) {
    char* e = nullptr;
    const unsigned long l = strtoul(line, &e, 16);
    if (e == line || !l) return false;
    while (*e == ' ' || *e == '\t') e++;
    if (*e++ != '=') return false;
    Boat b;
    for (int k = 0; k < kKinds; k++) {
        char* n = nullptr;
        const long x = strtol(e, &n, 10);
        if (n == e || x < 0 || x >= kAll[k].levels) return false;
        b.up.at[k] = static_cast<uint8_t>(x), e = n;
    }
    for (;;) {
        while (*e == ' ' || *e == '\t') e++;
        if (!*e || *e == '\r' || *e == '\n') break;
        char* n = nullptr;
        const uint32_t slot = static_cast<uint32_t>(strtoul(e, &n, 16));
        if (n == e || *n != ':') return false;
        e = n + 1;
        const uint32_t item = static_cast<uint32_t>(strtoul(e, &n, 16));
        if (n == e || !slot || !item || !(several(slot) ? b.add(slot, item) : b.put(slot, item))) return false;
        e = n;
    }
    look = static_cast<uint32_t>(l), out = b;
    return true;
}
inline size_t format(char* to, size_t room, uint32_t look, const Boat& b) {
    int n = snprintf(to, room, "%08X = %d %d %d", look, b.up.at[kEngine], b.up.at[kPropeller], b.up.at[kTurbo]);
    for (int i = 0; i < b.mods && n > 0 && static_cast<size_t>(n) < room; i++) n += snprintf(to + n, room - n, " %08X:%08X", b.mod[i].slot, b.mod[i].item);
    if (n > 0 && static_cast<size_t>(n) < room) n += snprintf(to + n, room - n, "\n");
    return n < 0 || static_cast<size_t>(n) >= room ? 0 : static_cast<size_t>(n);
}
constexpr size_t kLine = 24 + kItems * 18 + 2;  // the longest line

// ---- with the game and the file ----
Boat of(uint32_t look);                  // none: all stock
void overlay(const Boat& b, mods::On& o);  // what was bought for it, in the list of what it has
void set(uint32_t look, const Boat& b);  // and into the save and the file at once (work.h); and put on the boat again
void load(const wchar_t* folder);          // once, at the start: ViceGarageBoats-upgrades.txt there
void adopt();  // every so often, once it is certain what the player owns: the registered boats this save's data does not name yet
// Every so often from the script: the boat the player drives, if it is a registered one with upgrades, gets them (again, when it was made anew).
void inShop(uint64_t a, uint64_t b);  // that boat is in a boat shop now, 0: none
void keep();

// What another mod's pictures of the boats need (ViceGaragePics; over VISE's event bus, without it nobody hears): which boats had work done at Rub 'n' Tug, as a
// number that changes with it, and that work on a copy of the boat they have made.
uint32_t markOf(const Boat& b);  // 0: nothing that shows
void startSharing();
void stopSharing();
void share();  // from the script, every frame

}  // namespace upgrades
