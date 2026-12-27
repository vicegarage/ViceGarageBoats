// Colour choices that are one of the boat's own paints, what the paints are called, and the order of a page of choices. Test: tests/worn_test.cpp.
#pragma once
#include <cstdint>
#include <initializer_list>

#include "light_names.h"

// Choices that have no colour of their own but wear one of the boat's paints, 1 to 4 (every colour choice looked at under two sets of paints:
// docs/traces/2026-12-25_follows). They stand first on their page, under the paint's name (the user, 2026-12-24). faded: boards painted with it, lighter.
struct Worn { uint32_t item; uint8_t zone; bool faded; };
inline constexpr Worn kWorn[] = {
    {0xFA1BD766, 1, false}, {0x2C8F3C4C, 2, false}, {0x0BE17B2D, 3, false}, {0xDAAF98CA, 4, false},  // upper hull
    {0xFCA5D8B6, 1, false}, {0xC4BCE8E9, 2, false}, {0xAA74B459, 3, false}, {0xE129A1C2, 4, false},  // lower hull
    {0x6AF649FE, 1, false}, {0xCD368E9D, 2, false},                                                  // hardtop
    {0x716F9AF3, 1, false}, {0xBB34AE7C, 2, false}, {0xCDE2D3D8, 3, false},                          // handrails
    {0x68707B9A, 1, false}, {0xC540B541, 3, false},                                                  // primary decking
    {0xC4AED07D, 1, true}, {0xD5F97312, 2, true}, {0xABC31EA6, 3, true},
    {0x6037751B, 1, false}, {0x03C13C30, 3, false},                                                  // engine casing
    {0x17570A73, 1, false},                                                                          // casing detail 3
    {0x7AE119C2, 1, false}, {0xF4FA8DEF, 2, false},                                                  // cabin 3 (Torlan)
    {0x4AB15688, 1, false},                                                                          // interior decor (Dibnah)
};
// Choices not offered on one boat.
struct LeftOut { uint32_t model, item; };
inline constexpr LeftOut kLeftOut[] = {
    {0x3AA11345, 0xC4AED07D}, {0x3AA11345, 0xD5F97312}, {0x3AA11345, 0xABC31EA6}, {0x3AA11345, 0x68707B9A}, {0x3AA11345, 0xC540B541},  // Nepa's decking in its paints (the user, 2026-12-24)
};
constexpr bool leftOut(uint32_t model, uint32_t item) {
    for (const LeftOut& l : kLeftOut)
        if (l.model == model && l.item == item) return true;
    return lightLeftOut(model, item);
}
constexpr const Worn* wornBy(uint32_t item) {
    for (const Worn& w : kWorn)
        if (w.item == item) return &w;
    return nullptr;
}
// What a paint is called: 1 primary, 2 secondary, 3 trim, 4 accent, 5 detail. On the Nepa the second paint is the one on the big tubes and the first the one on
// the small things (the user's words, 2026-12-24): there each is called what the player sees. The other way round it is the same.
constexpr int calledZone(uint32_t model, int zone) {
    constexpr int nepa[] = {0, 2, 1, 4, 3, 5};
    return model == 0x3AA11345 && zone >= 0 && zone <= 5 ? nepa[zone] : zone;
}
// The items of a page in the order they are shown: those that wear a paint first, by paint, then lights off, then the others as they are. The number put into to.
inline int inOrder(uint32_t model, const uint32_t* items, int count, uint32_t* to) {
    int n = 0;
    for (int zone = 1; zone <= 4; zone++)
        for (const bool faded : {false, true})
            for (int i = 0; i < count; i++)
                if (const Worn* w = wornBy(items[i]); w && calledZone(model, w->zone) == zone && w->faded == faded && !leftOut(model, items[i])) to[n++] = items[i];
    for (const bool dark : {true, false})  // of lights the dark one first
        for (int i = 0; i < count; i++)
            if (!wornBy(items[i]) && !leftOut(model, items[i]) && lightOff(model, items[i]) == dark) to[n++] = items[i];
    return n;
}
