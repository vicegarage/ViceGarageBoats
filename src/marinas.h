// The marinas: their ids, prices and berths. The ids are in people's saves: never change them.
#pragma once
#include <cstdint>

namespace marinas {

// The game's way to make a number of a text's name (joaat).
constexpr uint32_t textKey(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) h += static_cast<uint8_t>(*s), h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}

struct Berth { float x, y, heading; };  // degrees, 0 north, turning left: the bow points at open water
struct Marina {
    uint32_t item, award, place, area;
    int home;  // goes on sale with this home
    uint32_t dollars;
    const Berth* berths;
    int count;
    const char* name;
    uint32_t region;  // the game's text for the part of the map it is in, as the realty app shows it
    struct { float x, y, z; } at;  // its icon on the map, on land
    struct { float x, y; } dock;   // open water by its pump or lift, where boats are registered
};

constexpr int kBerths = 15;  // the most one can have: the game's lists of spots have room for 15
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

// Measured in the game: 14 x 6 m of open water each, the stern to the quay, and 25 m free ahead.
inline constexpr Berth kGellhorn[] = {
    {-6642, 4267, 60}, {-6636, 4274, 60}, {-6624, 4290, 60}, {-6621, 4297, 60}, {-6619, 4305, 60}, {-6618, 4314, 60},
    {-6615, 4321, 60}, {-6612, 4328, 60}, {-6607, 4334, 60}, {-6601, 4340, 60},
};
inline constexpr Berth kBayside[] = {
    {-227, 898, 280}, {-229, 909, 280}, {-231, 921, 280}, {-235, 945, 280}, {-236, 953, 280},
    {-238, 962, 280}, {-240, 974, 280}, {-243, 994, 280}, {-246, 1009, 280}, {-246, 1017, 280},
};
inline constexpr Berth kOceanBeach[] = {
    {1200, 1647, 120}, {1197, 1633, 120}, {1207, 1628, 120}, {1210, 1620, 120}, {1213, 1612, 120},
    {1214, 1666, 300}, {1217, 1658, 300}, {1225, 1636, 300}, {1228, 1629, 300}, {1231, 1622, 300},
};
inline constexpr Berth kTequesta[] = {
    {59, -887, 330}, {67, -891, 330}, {74, -894, 330}, {81, -898, 330}, {88, -901, 330}, {95, -904, 330}, {102, -907, 330},
};
template <int N> constexpr int countOf(const Berth (&)[N]) { static_assert(N <= kBerths); return N; }

inline constexpr Marina kAll[] = {
    {0x7647B511, 0x7647B5B1, 0x7647B5E1, 0x7647B5D1, 2, 5000, kGellhorn, countOf(kGellhorn),
     "Gellhorn Boatyard", textKey("region_port_gellhorn_name"), {-6601, 4301, 4}, {-6585, 4350}},
    {0x7647B512, 0x7647B5B2, 0x7647B5E2, 0x7647B5D2, 3, 65000, kBayside, countOf(kBayside),
     "Bayside Marina", textKey("region_bayside_name"), {-252, 955, 2.5f}, {-163, 993}},
    {0x7647B513, 0x7647B5B3, 0x7647B5E3, 0x7647B5D3, 4, 250000, kOceanBeach, countOf(kOceanBeach),
     "Ocean Beach Pier", textKey("region_ocean_beach_name"), {1220, 1640, 2}, {1231, 1609}},
    {0x7647B514, 0x7647B5B4, 0x7647B5E4, 0x7647B5D4, 5, 500000, kTequesta, countOf(kTequesta),
     "Tequesta Dock", textKey("region_tequesta_retreat_name"), {72, -910, 2.5f}, {85, -881}},
};
constexpr int kCount = sizeof(kAll) / sizeof(kAll[0]);

// Which marina an item or a place is. -1: none.
constexpr int byItem(uint32_t item) {
    for (int i = 0; i < kCount; i++)
        if (kAll[i].item == item) return i;
    return -1;
}
constexpr int byPlace(uint32_t place) {
    for (int i = 0; i < kCount; i++)
        if (kAll[i].place == place) return i;
    return -1;
}

}  // namespace marinas
