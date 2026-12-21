#include "boat_rules.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "boats.h"

namespace boats {

const Kind* byItem(uint32_t item) {
    const Kind* end = kKinds + kCount;
    const Kind* k = std::lower_bound(kKinds, end, item, [](const Kind& a, uint32_t b) { return a.item < b; });
    return k != end && k->item == item ? k : nullptr;
}
const Kind* byModel(uint32_t model) {
    const Kind* any = nullptr;
    for (const Kind& k : kKinds)
        if (k.model == model && (!any || (k.keeps && !any->keeps))) any = &k;
    return any;
}

Refuse refuse(const Order& o) {
    if (o.boat && !o.water) return o.inSight ? Refuse::view : Refuse::water;
    if (!o.inUse || o.boatInUse == o.boat) return Refuse::no;
    if (o.boatInUse) return o.berth ? Refuse::no : Refuse::berth;
    return o.space ? Refuse::no : Refuse::space;
}

bool inView(const Eye& e, float x, float y, float radius) {
    const float dx = x - e.x, dy = y - e.y, away = std::sqrt(dx * dx + dy * dy + e.above * e.above);
    if (away < radius + 3) return true;
    const float ahead = (std::cos(e.pitch) * (dy * std::cos(e.yaw) - dx * std::sin(e.yaw)) - std::sin(e.pitch) * e.above) / away;
    const float off = std::acos(std::fmax(-1.f, std::fmin(1.f, ahead)));
    return off - std::asin(radius / away) < e.half;
}

float halfWidth(float fov) {
    if (fov > 3.2f) fov *= .0174532925f;
    if (!(fov > .05f && fov < 2.6f)) return 1.2f;
    return std::atan(std::tan(fov / 2) * 2.4f) + .12f;
}

Spot onWater(float x, float y, float length, At isWater, At isSolid, At seen, void* self) {
    constexpr float kTurn = 6.28318531f;
    constexpr int kWays = 24, kAround = 8;
    const float hull = length / 2 + 2;
    // Points all round it and halfway in, so that no narrow pier or bank goes unseen.
    auto all = [&](float cx, float cy, At ask, bool want) {
        if (ask(self, cx, cy) != want) return false;
        for (float r : {hull, hull / 2})
            for (int i = 0; i < kAround; i++)
                if (ask(self, cx + r * std::sin(kTurn * i / kAround), cy + r * std::cos(kTurn * i / kAround)) != want) return false;
        return true;
    };
    bool inSight = false;
    const float ranges[2][2] = {{kHidden + length / 2, kFurthest}, {kNearest + length / 2, kHidden + length / 2 - 1}};
    for (const auto& range : ranges)
        for (float away = range[0]; away <= range[1]; away += 4)
            for (int i = 0; i < kWays; i++) {
                const float a = kTurn * i / kWays, cx = x + away * std::sin(a), cy = y + away * std::cos(a);
                const bool looked = seen(self, cx, cy);
                if (looked && inSight) continue;
                if (!all(cx, cy, isWater, true) || !all(cx, cy, isSolid, false)) continue;
                if (looked) { inSight = true; continue; }
                // a runs to the right from north and the game's headings to the left; a quarter turn puts the boat's side to the player.
                return {true, cx, cy, std::remainder(kTurn / 4 - a, kTurn)};
            }
    Spot none;
    none.inSight = inSight;
    return none;
}

FlagRow flagRow(const uint8_t* rows, uint32_t room, uint32_t count, uint32_t key) {
    if (!rows || !key || !room || (room & (room - 1))) return {};
    for (uint32_t i = key & (room - 1), n = 0; n < room; i = (i + 1) & (room - 1), n++) {
        uint32_t k;
        memcpy(&k, rows + size_t(i) * 16, 4);
        if (k == key) return {static_cast<int>(i), true};
        if (!k) return {count < room / 4 * 3 ? static_cast<int>(i) : -1, false};
    }
    return {};
}

Dock atDock(const AtDock& d) {
    if (d.metres > kDockRadius || d.speed > kDockSpeed) return Dock::wait;
    if (!d.boat) return Dock::notBoat;
    if (d.mine) return Dock::mine;
    if (!d.keeps) return Dock::kind;
    if (!d.marinas) return Dock::marina;
    if (d.berths < (d.inUse && d.boatInUse ? 2 : 1)) return Dock::berth;
    if (d.inUse && !d.boatInUse && d.loose >= kLoose) return Dock::room;
    return Dock::yes;
}

}  // namespace boats
