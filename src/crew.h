// The women of Boat Hoes, at a boat's wheel (bring.h) or a truck's (haul.h): making one, what she says, and taking things away again. Script fiber only.
#pragma once
#include <cstdint>
#include <cstring>

#include "game_calls.h"

namespace crew {

constexpr uint64_t kGirl = 0x6DB272CD165157FAull;  // a_f_y_aa_localsexy_swim_athletic_mid_00
constexpr uint64_t kDeletePed = 0x066C9A3A33F10EBFull, kDeleteVehicle = 0x73B58F071DF56F62ull;

inline bool yes(uint64_t r) { return r & 0xFF; }
inline float number(uint64_t r) { const uint32_t u = static_cast<uint32_t>(r); float f; memcpy(&f, &u, 4); return f; }
inline float heading(const calls::Handle& h) { return number(host::native(0x91D0AAF83DCF226Aull, {h.a, h.b})); }  // GET_ENTITY_HEADING, radians
inline bool loaded(uint64_t model) {
    if (yes(host::native(0x622A2E49ED7C4747ull, {model}))) return true;  // HAS_MODEL_LOADED
    host::native(0x9DB903CF05D701C5ull, {model, 0});                     // REQUEST_MODEL
    return false;
}
void takeAway(calls::Handle& h, uint64_t deleteNative);
void toWorld(calls::Handle& h, bool person);  // the game's from now on: it clears it away by itself

// Asked every frame until she is there; asked: whether she was asked for already. She does nothing of her own accord, and is silent.
bool makeGirl(calls::Handle& girl, const calls::Vec& at, float heading, bool& asked);
void hello(const calls::Handle& girl, const calls::Handle& player);
bool talks(const calls::Handle& girl);
void quiet(const calls::Handle& girl, bool on);

}  // namespace crew
