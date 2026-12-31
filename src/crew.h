// The women of Boat Hoes, at a boat's wheel (bring.h) or a truck's (haul.h): making one, what she says, and taking things away again. Script fiber only.
#pragma once
#include <cstdint>
#include <cstring>
#include <initializer_list>

#include "game_calls.h"

namespace crew {

constexpr uint64_t kGirl = 0x6DB272CD165157FAull;  // a_f_y_aa_localsexy_swim_athletic_mid_00
constexpr uint64_t kDeletePed = 0x066C9A3A33F10EBFull, kDeleteVehicle = 0x73B58F071DF56F62ull;

inline bool yes(uint64_t r) { return r & 0xFF; }
inline float number(uint64_t r) { const uint32_t u = static_cast<uint32_t>(r); float f; memcpy(&f, &u, 4); return f; }
inline float heading(const calls::Handle& h) { return number(host::native(0x91D0AAF83DCF226Aull, {h.a, h.b})); }  // GET_ENTITY_HEADING, radians
// The models a delivery needs, asked for every frame until they are there. Every request counts and a release takes one away (measured 2026-12-29): so each is asked for once,
// and let go once, when all of it is made.
class Models {
    uint64_t held_[4] = {};
public:
    bool ready(std::initializer_list<uint64_t> models) {
        bool all = true;
        for (const uint64_t m : models) {
            uint64_t* free = nullptr;
            bool mine = false;
            for (uint64_t& h : held_) mine |= h == m, free = !h && !free ? &h : free;
            if (!mine && free) *free = m, host::native(0x9DB903CF05D701C5ull, {m, 0});  // REQUEST_MODEL
            all &= yes(host::native(0x622A2E49ED7C4747ull, {m}));                       // HAS_MODEL_LOADED
        }
        return all;
    }
    void letGo() {
        for (uint64_t& h : held_)
            if (h) host::native(0xD742B065B5269106ull, {h}), h = 0;  // SET_MODEL_AS_NO_LONGER_NEEDED
    }
};
void takeAway(calls::Handle& h, uint64_t deleteNative);
void toWorld(calls::Handle& h, bool person);  // the game's from now on: it clears it away by itself

// Asked every frame until she is there; asked: whether she was asked for already. She does nothing of her own accord, and is silent.
bool makeGirl(calls::Handle& girl, const calls::Vec& at, float heading, bool& asked);
void hello(const calls::Handle& girl, const calls::Handle& player);
bool talks(const calls::Handle& girl);
void quiet(const calls::Handle& girl, bool on);

}  // namespace crew
