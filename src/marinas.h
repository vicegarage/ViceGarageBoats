// The marinas: their ids, prices and berths. The ids are in people's saves: never change them.
#pragma once
#include <cstdint>
#include <cstdio>
#include <initializer_list>

#include "words.h"
#include "sizes.h"

namespace marinas {

// The game's way to make a number of a text's name (joaat).
constexpr uint32_t textKey(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) h += static_cast<uint8_t>(*s), h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}

using sizes::Size;
struct Berth { float x, y, heading; Size size; };  // where the boat's own point is; degrees, 0 north, turning left
struct Marina {
    uint32_t item, award, place, area;
    int home;  // goes on sale with this home
    uint32_t dollars;
    const Berth* berths;
    int count;
    const char* name;
    uint32_t region;  // the game's text for the part of the map it is in, as the realty app shows it
    struct { float x, y, z; } at;  // its icon on the map, where one can stand
};

constexpr int kBerths = sizes::kFirst[sizes::kCount];  // the most one can have: the game's lists of spots have room for 15
#ifdef VGB_EDITOR  // a test build: each marina takes this many boats more, of any size, for which there is no place at the pier
constexpr int kSpare = 50;
#else
constexpr int kSpare = 0;
#endif
constexpr int kSlots = kBerths + kSpare;  // the spare ones' slots come after the berths'
constexpr float kWaterline = 0.3f;
// The slot of a berth. No slot of the game's or of ViceGarage's has such a number, so nothing but a boat fits in one.
constexpr uint32_t berthName(int i) {
    char s[] = "slotid_vehicle_200";
    s[16] = static_cast<char>('0' + i / 10), s[17] = static_cast<char>('0' + i % 10);
    return textKey(s);
}
constexpr int kCarSlots = 20;  // the game's own for cars: "slotid_vehicle_0" to 19
constexpr uint32_t carSlotName(int i) {
    char s[] = "slotid_vehicle_00";
    if (i < 10) s[15] = static_cast<char>('0' + i), s[16] = 0;
    else s[15] = static_cast<char>('0' + i / 10), s[16] = static_cast<char>('0' + i % 10);
    return textKey(s);
}
static_assert(carSlotName(3) == textKey("slotid_vehicle_3") && carSlotName(19) == textKey("slotid_vehicle_19"));

// Each one is a place where the game itself lets a boat of that size dock, the small ones first. At Ocean Beach, and the small ones at Bayside, the boats
// lie with the bow out, a little further off the pier than they docked, as most are longer behind their own point than before it.
inline constexpr Berth kVisitorCenter[] = {
    {-6351.13f, 4671.19f, 158.6f, Size::small},
    {-6356.75f, 4657.86f, 158.5f, Size::small},
    {-6361.99f, 4644.35f, 157.5f, Size::small},
};
inline constexpr Berth kBayside[] = {
    {-195.93f, 948.25f, 10.3f, Size::small},
    {-190.08f, 948.98f, 9.5f, Size::small},
    {-187.38f, 932.74f, 188.7f, Size::small},
    {-192.89f, 931.78f, 189.8f, Size::small},
    {-179.77f, 943.31f, 17.6f, Size::medium},
};
inline constexpr Berth kOceanBeach[] = {
    {1375.35f, 1682.34f, 179.9f, Size::small},
    {1380.35f, 1682.36f, 180.0f, Size::small},
    {1386.80f, 1682.39f, 182.1f, Size::small},
    {1375.24f, 1701.64f, 0.5f, Size::small},
    {1380.52f, 1701.66f, 0.8f, Size::small},
    {1386.91f, 1701.88f, 357.5f, Size::small},
    {1368.39f, 1679.63f, 180.1f, Size::medium},
    {1368.07f, 1704.28f, 0.5f, Size::medium},
    {1354.68f, 1691.74f, 179.4f, Size::big},
};
inline constexpr Berth kTequesta[] = {
    {61.78f, -894.37f, 245.0f, Size::medium},
    {84.95f, -903.58f, 65.1f, Size::big},
};
// Alongside the finger pier, one on each side (the user, 2026-12-27); the pier runs a little askew.
inline constexpr Berth kBrians[] = {
    {-2529.5f, -5732.4f, 94.4f, Size::small},
    {-2529.5f, -5739.9f, 94.4f, Size::small},
};
template <int N> constexpr int countOf(const Berth (&)[N]) { static_assert(N <= kBerths); return N; }

inline constexpr Marina kAll[] = {
    {0x7647B511, 0x7647B5B1, 0x7647B5E1, 0x7647B5D1, 2, 5000, kVisitorCenter, countOf(kVisitorCenter),
     "Visitor Center Dock", textKey("region_port_gellhorn_name"), {-6337, 4664, 1.5f}},
    {0x7647B512, 0x7647B5B2, 0x7647B5E2, 0x7647B5D2, 3, 65000, kBayside, countOf(kBayside),
     "Bayside Marina", textKey("region_bayside_name"), {-190, 940, 1.5f}},
    {0x7647B513, 0x7647B5B3, 0x7647B5E3, 0x7647B5D3, 4, 250000, kOceanBeach, countOf(kOceanBeach),
     "Ocean Beach Marina", textKey("region_ocean_beach_name"), {1396, 1692, 2.5f}},
    {0x7647B514, 0x7647B5B4, 0x7647B5E4, 0x7647B5D4, 5, 150000, kTequesta, countOf(kTequesta),
     "Tequesta Dock", textKey("region_tequesta_retreat_name"), {72, -910, 2.5f}},
    {0x7647B515, 0x7647B5B5, 0x7647B5E5, 0x7647B5D5, 2, 10000, kBrians, countOf(kBrians),
     "Brian's Marina", textKey("region_key_lento_name"), {-2523, -5735.5f, 1.5f}},
};
constexpr int kCount = sizeof(kAll) / sizeof(kAll[0]);

constexpr int countOf(const Marina& m, Size s) {
    int n = 0;
    for (int i = 0; i < m.count; i++) n += m.berths[i].size == s;
    return n;
}
// The number of a berth's slot: those of its size, in their order.
constexpr int slotOf(const Marina& m, int berth) {
    int n = sizes::kFirst[static_cast<int>(m.berths[berth].size)];
    for (int i = 0; i < berth; i++) n += m.berths[i].size == m.berths[berth].size;
    return n;
}
// Whether that is the slot of a spare one.
constexpr bool isSpare(uint32_t slot) {
    for (int i = kBerths; i < kSlots; i++)
        if (berthName(i) == slot) return true;
    return false;
}
constexpr bool roomForAll() {
    for (const Marina& m : kAll)
        for (const Size s : {Size::small, Size::medium, Size::big})
            if (countOf(m, s) > sizes::roomFor(s)) return false;
    return true;
}
static_assert(roomForAll(), "a marina has more berths of one size than there are slots");

// Which marina an item or a place is. -1: none.
constexpr int byItem(uint32_t item) {
    for (int i = 0; i < kCount; i++)
        if (kAll[i].item == item) return i;
    return -1;
}
// What a marina has, for the realty app and the mod's own page: "4 small and 1 medium berth".
inline const char* asItIs(const char* text) { return text; }
inline void berthsText(const Marina& m, char* to, size_t size, const char* (*say)(const char*) = asItIs) {
    const char* const names[] = {EN("{count} small"), EN("{count} medium"), EN("{count} big")};
    int kinds = 0, said = 0, last = 0;
    char list[160] = "", one[64], so[160];
    for (int z = 0; z < sizes::kCount; z++) kinds += countOf(m, static_cast<Size>(z)) > 0;
    for (int z = 0; z < sizes::kCount; z++)
        if (const int c = countOf(m, static_cast<Size>(z)))
            words::fill(one, say(names[z]), {{"count", words::Number(c)}}), memcpy(so, list, sizeof(so)),
                words::fill(list, "{so}{and}{one}", {{"so", so}, {"and", !said ? "" : said + 1 == kinds ? say(EN(" and ")) : say(EN(", "))}, {"one", one}}), said++, last = c;
    words::fill(to, size, say(last == 1 ? EN("{sizes} berth") : EN("{sizes} berths")), {{"sizes", list}});
}
constexpr int byPlace(uint32_t place) {
    for (int i = 0; i < kCount; i++)
        if (kAll[i].place == place) return i;
    return -1;
}

}  // namespace marinas
