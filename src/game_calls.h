// The native calls the mod's script uses, by name. Script fiber only.
#pragma once
#include <cstdint>
#include <cstring>

#include "boat_rules.h"
#include "host.h"

namespace calls {

struct Handle {
    uint64_t a = 0, b = 0;
    explicit operator bool() const { return a || b; }
    bool operator==(const Handle& o) const { return a == o.a && b == o.b; }
};
struct Vec { float x = 0, y = 0, z = 0; };

inline uint64_t s32(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
inline uint64_t bits(float v) { uint32_t u; memcpy(&u, &v, 4); return u; }
inline uint64_t two(float x, float y) { return bits(x) | bits(y) << 32; }

inline Handle player() { Handle h; h.a = host::native(0x6471F11FF69D8A77ull, {}, &h.b); return h; }
inline bool exists(const Handle& h) { return h && (host::native(0xD1F0E9882BD42914ull, {h.a, h.b}) & 0xFF); }
inline Vec position(const Handle& h) {  // GET_ENTITY_COORDS
    uint64_t z = 0;
    const uint64_t xy = host::native(0x6C660BB25792A0F9ull, {h.a, h.b, 0}, &z);
    Vec v;
    memcpy(&v.x, &xy, 8), memcpy(&v.z, &z, 4);
    return v;
}
inline Handle vehicleOf(const Handle& ped) { Handle h; h.a = host::native(0xE5D157829F6B52FEull, {ped.a, ped.b, 0}, &h.b); return h; }  // GET_VEHICLE_PED_IS_USING
inline float speed(const Handle& h) { const uint32_t u = static_cast<uint32_t>(host::native(0x5ACC207E04945AEFull, {h.a, h.b})); float v; memcpy(&v, &u, 4); return v; }  // GET_ENTITY_SPEED, m/s
inline bool frozen(const Handle& h) { return host::native(0xA848BFF0F7C2B682ull, {h.a, h.b}) & 0xFF; }
inline uint32_t inventoryOf(const Handle& ped) { return static_cast<uint32_t>(host::native(0x5C09919CEC2DCB5Dull, {ped.a, ped.b})); }
inline int ownedCount(uint32_t inventory, uint32_t item) { return static_cast<int>(host::native(0x0368842118780FA2ull, {s32(inventory), item, 1})); }
// GET_FINAL_RENDERED_CAM_COORD, _ROT and _FOV: what is on the screen, whoever's camera it is.
inline boats::Eye eye() {
    uint64_t z = 0, yaw = 0;
    const uint64_t at = host::native(0x13D4BE90ACAD1FDAull, {}, &z), rot = host::native(0x7A22D9359FD97A42ull, {2}, &yaw);
    const uint32_t fov = static_cast<uint32_t>(host::native(0xE1AF7095FB508868ull, {}));
    float f;
    boats::Eye e;
    memcpy(&e.x, &at, 4), memcpy(&e.y, reinterpret_cast<const char*>(&at) + 4, 4), memcpy(&e.pitch, &rot, 4), memcpy(&e.yaw, &yaw, 4), memcpy(&f, &fov, 4);
    memcpy(&e.above, &z, 4);  // the sea is at about 0
    e.half = boats::halfWidth(f);
    return e;
}
constexpr uint32_t kOwnerA = 0xC0000002, kOwnerB = 0xC0000003;  // what the two characters own

}  // namespace calls
