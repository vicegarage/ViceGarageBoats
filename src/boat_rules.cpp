#include "boat_rules.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <queue>
#include <vector>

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

namespace {
// Squares of water round the player, each asked for once and only when the search comes to it.
struct Squares {
    static constexpr float kSize = 3;
    static constexpr int kHalf = static_cast<int>((kFurthest + 12) / kSize), kSide = 2 * kHalf + 1;
    float x, y;
    At isWater, isSolid;
    void* self;
    const Point* from;
    std::vector<uint8_t> known = std::vector<uint8_t>(kSide * kSide);  // 0 not asked, 1 open, 2 not
    Point mid(int c) const { return {x + (c % kSide - kHalf) * kSize, y + (c / kSide - kHalf) * kSize}; }
    float away(int c) const { return std::hypot(static_cast<float>(c % kSide - kHalf), static_cast<float>(c / kSide - kHalf)) * kSize; }
    bool ask(const Point& p) const {  // the boat itself is no obstacle
        return isWater(self, p.x, p.y) && ((from && std::hypot(p.x - from->x, p.y - from->y) < 12) || !isSolid(self, p.x, p.y));
    }
    bool open(int cx, int cy) {
        if (cx < 0 || cy < 0 || cx >= kSide || cy >= kSide) return false;
        uint8_t& k = known[cy * kSide + cx];
        if (!k) {
            const Point p = mid(cy * kSide + cx);
            k = ask(p) ? 1 : 2;
        }
        return k == 1;
    }
    bool room(int c, float radius) {  // open all round
        const int n = static_cast<int>(radius / kSize), cx = c % kSide, cy = c / kSide;
        if (!open(cx, cy)) return false;
        for (int dy = -n; dy <= n; dy++)
            for (int dx = -n; dx <= n; dx++)
                if ((dx * dx + dy * dy) * kSize * kSize <= radius * radius && !open(cx + dx, cy + dy)) return false;
        return true;
    }
    bool straight(int a, int b, float radius) {
        const Point p = mid(a), q = mid(b);
        const int n = 1 + static_cast<int>(std::hypot(q.x - p.x, q.y - p.y) / (kSize / 2));
        for (int i = 0; i <= n; i++) {
            const float cx = a % kSide + (b % kSide - a % kSide) * static_cast<float>(i) / n, cy = a / kSide + (b / kSide - a / kSide) * static_cast<float>(i) / n;
            if (!room(static_cast<int>(cy + .5f) * kSide + static_cast<int>(cx + .5f), radius)) return false;
        }
        return true;
    }
};
// The last metres, in squares of 1 m: where the outline of the boat fits.
struct Berthing {
    static constexpr int kHalf = 60, kSide = 2 * kHalf + 1;
    static constexpr float kNear = 25, kRunIn = 15;  // m from the player to the boat's middle at most; how far it comes straight in
    Squares& s;
    float ahead, beside;  // half the outline, with some room
    std::vector<uint8_t> known = std::vector<uint8_t>(kSide * kSide);
    bool open(float px, float py) {
        const int cx = static_cast<int>(std::lround(px - s.x)) + kHalf, cy = static_cast<int>(std::lround(py - s.y)) + kHalf;
        if (cx < 0 || cy < 0 || cx >= kSide || cy >= kSide) return false;
        uint8_t& k = known[cy * kSide + cx];
        if (!k) k = s.ask({s.x + cx - kHalf, s.y + cy - kHalf}) ? 1 : 2;
        return k == 1;
    }
    bool fits(const Point& p, float dx, float dy) {  // dx, dy: where the bow points; with the run-in behind it
        for (float a = ahead; a > -ahead - kRunIn; a -= 1)
            for (float b : {0.f, beside, -beside, beside / 2, -beside / 2})
                if (!open(p.x + a * dx + b * dy, p.y + a * dy - b * dx)) return false;
        return true;
    }
};
}  // namespace

Way wayOverWater(float x, float y, float length, At isWater, At isSolid, At seen, void* self, const Point* from, float width) {
    constexpr int kSide = Squares::kSide;
    constexpr float kBeam = 4.5f;  // room to each side on the way
    const float hull = length / 2 + 2;
    Squares s{x, y, isWater, isSolid, self, from};
    struct Start { int cell; Point end; bool alongside; };
    std::vector<Start> starts;
    std::vector<int> back(kSide * kSide, -1);
    std::vector<float> cost(kSide * kSide, 1e9f);
    std::vector<int> wide;
    for (int c = 0; c < kSide * kSide; c++)
        if (c % kSide % 2 == 0 && c / kSide % 2 == 0 && s.away(c) <= kReach) wide.push_back(c);  // every other square will do
    std::sort(wide.begin(), wide.end(), [&](int a, int b) { const float p = s.away(a), q = s.away(b); return p != q ? p < q : a < b; });
    if (width > 0) {
        Berthing in{s, length / 2 + 1, width / 2 + .9f};
        std::vector<Point> by;
        for (float dy = -Berthing::kNear; dy <= Berthing::kNear; dy++)
            for (float dx = -Berthing::kNear; dx <= Berthing::kNear; dx++)
                if (const float d = std::hypot(dx, dy); d <= Berthing::kNear && d > width / 2 + 1) by.push_back({x + dx, y + dy});
        std::stable_sort(by.begin(), by.end(), [&](const Point& a, const Point& b) { return std::hypot(a.x - x, a.y - y) < std::hypot(b.x - x, b.y - y); });
        for (const Point& p : by) {
            if (starts.size() >= 12) break;  // the nearest dozen will do
            if (!in.open(p.x, p.y)) continue;
            for (int i = 0; i < 16; i++) {
                const float a = 6.28318531f * i / 16, dx = std::sin(a), dy = std::cos(a);
                if (!in.fits(p, dx, dy)) continue;
                const int cx = static_cast<int>(std::lround((p.x - dx * Berthing::kRunIn - x) / Squares::kSize)) + Squares::kHalf;
                const int cy = static_cast<int>(std::lround((p.y - dy * Berthing::kRunIn - y) / Squares::kSize)) + Squares::kHalf;
                if (const int c = cy * kSide + cx; s.room(c, width / 2 + 1)) starts.push_back({c, p, true});
            }
        }
    }
    for (const int c : wide) starts.push_back({c, {}, false});
    Way way;
    int made = -1, near = -1;
    Point end;
    for (const auto& [start, stop, alongside] : starts) {
        if (cost[start] < 1e9f || (!alongside && !s.room(start, hull))) continue;  // a pool with no way out: the next water that does not belong to it
        using Item = std::pair<float, int>;
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> next;
        cost[start] = 0, next.push({0.f, start});
        while (!next.empty() && made < 0) {
            const auto [so, c] = next.top();
            next.pop();
            if (so > cost[c]) continue;
            const Point p = s.mid(c);
            const float away = s.away(c);
            if (from) {
                if (std::hypot(p.x - from->x, p.y - from->y) < Squares::kSize) { made = c; break; }
            } else if (away >= kNearest + length / 2 && (away >= kHidden + length / 2 || near < 0) && s.room(c, hull)) {
                if (seen(self, p.x, p.y)) way.spot.inSight = true;
                else if (away >= kHidden + length / 2) { made = c; break; }
                else near = c;
            }
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    const int cx = c % kSide + dx, cy = c / kSide + dy;
                    if ((!dx && !dy) || cx < 0 || cy < 0 || cx >= kSide || cy >= kSide) continue;
                    const int n = cy * kSide + cx;
                    const float cn = so + (dx && dy ? 1.4142f : 1);
                    if (cn >= cost[n] || s.away(n) > kFurthest || !s.room(n, kBeam)) continue;
                    cost[n] = cn, back[n] = c, next.push({cn, n});
                }
        }
        if (made < 0) made = near;
        if (made >= 0) { way.alongside = alongside, end = stop; break; }
    }
    if (made < 0) return way;
    std::vector<int> all;
    for (int c = made; c >= 0; c = back[c]) all.push_back(c);
    for (size_t i = 0; i + 1 < all.size() && way.count < 23;) {  // only the corners
        size_t k = all.size() - 1;
        while (k > i + 1 && !s.straight(all[i], all[k], kBeam)) k--;
        way.at[way.count++] = s.mid(all[i = k]);
    }
    if (way.alongside) way.at[way.count++] = end;
    const Point p = s.mid(made), q = way.count ? way.at[0] : Point{x, y};
    if (!way.count) way.at[way.count++] = p;
    way.spot = {true, p.x, p.y, std::atan2(-(q.x - p.x), q.y - p.y), false};
    return way;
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

}  // namespace boats
