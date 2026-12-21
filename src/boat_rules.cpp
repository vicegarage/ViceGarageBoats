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
    const Spot* from;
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
    static constexpr int kHalf = 90, kSide = 2 * kHalf + 1;
    static constexpr float kNear = 25;  // m from the player to the boat's middle at most
    Squares& s;
    float ahead, beside, runIn;  // half the outline, with some room; how far it comes straight in
    std::vector<uint8_t> known = std::vector<uint8_t>(kSide * kSide);
    bool open(float px, float py) {
        const int cx = static_cast<int>(std::lround(px - s.x)) + kHalf, cy = static_cast<int>(std::lround(py - s.y)) + kHalf;
        if (cx < 0 || cy < 0 || cx >= kSide || cy >= kSide) return false;
        uint8_t& k = known[cy * kSide + cx];
        if (!k) k = s.ask({s.x + cx - kHalf, s.y + cy - kHalf}) ? 1 : 2;
        return k == 1;
    }
    bool fits(const Point& p, float dx, float dy) {  // dx, dy: where the bow points; with the run-in behind it
        for (float a = ahead; a > -ahead - runIn; a -= 1)
            for (float b : {0.f, beside, -beside, beside / 2, -beside / 2})
                if (!open(p.x + a * dx + b * dy, p.y + a * dy - b * dx)) return false;
        return true;
    }
};

// A way a boat can sail: only wide bends, as one that has to turn sharply overshoots and goes back and forth. Searched backwards from where it is to
// lie, in steps, each straight on or a little to one side.
struct Course {
    static constexpr int kWays = 16, kHalf = static_cast<int>(kFurthest / 6) + 2, kSide = 2 * kHalf + 1;  // directions; squares of 6 m
    static constexpr float kTurn = 6.28318531f / kWays;
    struct State { float cost = 1e9f; int back = -1; Point at; };
    Squares& s;
    float length, width;
    At seen;
    float step = std::fmin(std::fmax(length * 1.1f, 9.f), 30.f);  // makes bends of 2.5 times that: 23 m for a small boat, 75 m for a yacht
    std::vector<State> all = std::vector<State>(kSide * kSide * kWays);
    std::vector<uint8_t> free = std::vector<uint8_t>(Squares::kSide * Squares::kSide);  // 0 not asked, 1 room for the beam, 2 not
    int index(const Point& p, int way) const {  // way: where the bow points
        const int cx = static_cast<int>(std::lround((p.x - s.x) / 6)) + kHalf, cy = static_cast<int>(std::lround((p.y - s.y) / 6)) + kHalf;
        return cx < 0 || cy < 0 || cx >= kSide || cy >= kSide ? -1 : (cy * kSide + cx) * kWays + way;
    }
    int square(const Point& p) const {
        const int cx = static_cast<int>(std::lround((p.x - s.x) / Squares::kSize)) + Squares::kHalf, cy = static_cast<int>(std::lround((p.y - s.y) / Squares::kSize)) + Squares::kHalf;
        return cx < 0 || cy < 0 || cx >= Squares::kSide || cy >= Squares::kSide ? -1 : cy * Squares::kSide + cx;
    }
    bool room(const Point& p, bool leaving) {
        const int c = square(p);
        if (c < 0) return false;
        if (leaving) return s.room(c, width / 2 + 1);  // still beside the quay
        if (!free[c]) free[c] = s.room(c, std::max(4.5f, width / 2 + 2)) ? 1 : 2;
        return free[c] == 1;
    }
    // From there backwards to where the boat can be made, or to where it is. The last state, or -1.
    int search(const Point& from, int way, bool anyWay, Way& found) {
        using Item = std::pair<float, int>;
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> next;
        for (int w = 0; w < kWays; w++)
            if (const int i = index(from, w); (anyWay || w == way) && i >= 0 && all[i].cost > 1e8f) all[i] = {0, -1, from}, next.push({0.f, i});
        const float hull = length / 2 + 2;
        int near = -1;
        while (!next.empty()) {
            const auto [so, i] = next.top();
            next.pop();
            const State st = all[i];
            if (so > st.cost) continue;
            const int w = i % kWays, c = square(st.at);
            const float away = std::hypot(st.at.x - s.x, st.at.y - s.y);
            if (s.from) {
                if (std::hypot(st.at.x - s.from->x, st.at.y - s.from->y) < 8 && std::cos(w * kTurn + s.from->heading) > .7f) return i;  // headings turn left, ways right
            } else if (away >= kNearest + length / 2 && (away >= kHidden + length / 2 || near < 0) && c >= 0 && s.room(c, hull)) {
                if (seen(s.self, st.at.x, st.at.y)) found.spot.inSight = true;
                else if (away >= kHidden + length / 2) return i;
                else near = i;
            }
            for (int turn : {0, -1, 1}) {
                const int n = (w + turn + kWays) % kWays;
                const float a = (w + turn * .5f) * kTurn, dx = std::sin(a), dy = std::cos(a);
                const Point to{st.at.x - step * dx, st.at.y - step * dy};
                const int k = index(to, n);
                const float cost = so + step + (turn ? 4.f : 0.f);
                if (k < 0 || cost >= all[k].cost || std::hypot(to.x - s.x, to.y - s.y) > kFurthest) continue;
                bool clear = true;
                for (float m = 1.5f; m <= step && clear; m += 1.5f) clear = room({st.at.x - m * dx, st.at.y - m * dy}, so < 2 * step);
                if (clear) all[k] = {cost, i, to}, next.push({cost, k});
            }
        }
        return near;
    }
    Way follow(int i, const Point* end) {
        Way way;
        way.alongside = end;
        const Point p = all[i].at;
        for (int k = all[i].back, before = i; k >= 0; before = k, k = all[k].back)  // the ends of straight stretches and each step of a bend
            if (all[k].back < 0 || k % kWays != before % kWays || all[k].back % kWays != k % kWays)
                if (way.count < Way::kMost - 1) way.at[way.count++] = all[k].at;
        if (end || !way.count) way.at[way.count++] = end ? *end : p;
        way.spot = {true, p.x, p.y, std::remainder(-(i % kWays) * kTurn, 6.28318531f), false};
        return way;
    }
    Way find(const std::vector<int>& wide) {
        Way way;
        Berthing in{s, length * .55f + .6f, width / 2 + .7f + length * .03f, std::fmin(std::fmax(length * 1.5f, 15.f), 35.f)};
        std::vector<Point> by;
        for (float dy = -Berthing::kNear; dy <= Berthing::kNear; dy++)
            for (float dx = -Berthing::kNear; dx <= Berthing::kNear; dx++)
                if (const float d = std::hypot(dx, dy); d <= Berthing::kNear && d > width / 2 + 1) by.push_back({s.x + dx, s.y + dy});
        std::stable_sort(by.begin(), by.end(), [&](const Point& a, const Point& b) { return std::hypot(a.x - s.x, a.y - s.y) < std::hypot(b.x - s.x, b.y - s.y); });
        for (const Point& p : by) {
            if (!in.open(p.x, p.y)) continue;
            for (int w = 0; w < kWays; w++) {
                const float dx = std::sin(w * kTurn), dy = std::cos(w * kTurn);
                if (!in.fits(p, dx, dy)) continue;
                if (const int i = search({p.x - dx * in.runIn, p.y - dy * in.runIn}, w, false, way); i >= 0) return follow(i, &p);
            }
        }
        int tries = 0;
        for (const int c : wide)
            if (s.room(c, length / 2 + 2) && all[index(s.mid(c), 0)].cost > 1e8f && tries++ < 8)
                if (const int i = search(s.mid(c), 0, true, way); i >= 0) return follow(i, nullptr);
        return way;
    }
};
}  // namespace

Way wayOverWater(float x, float y, float length, At isWater, At isSolid, At seen, void* self, const Spot* from, float width) {
    constexpr int kSide = Squares::kSide;
    constexpr float kBeam = 4.5f;  // room to each side on the way
    const float hull = length / 2 + 2;
    Squares s{x, y, isWater, isSolid, self, from};
    std::vector<int> back(kSide * kSide, -1);
    std::vector<float> cost(kSide * kSide, 1e9f);
    std::vector<int> wide;
    for (int c = 0; c < kSide * kSide; c++)
        if (c % kSide % 2 == 0 && c / kSide % 2 == 0 && s.away(c) <= kReach) wide.push_back(c);  // every other square will do
    std::sort(wide.begin(), wide.end(), [&](int a, int b) { const float p = s.away(a), q = s.away(b); return p != q ? p < q : a < b; });
    if (width > 0)
        if (const Way way = Course{s, length, width, seen}.find(wide); way.spot.found) return way;
    Way way;
    int made = -1, near = -1;
    for (const int start : wide) {
        if (cost[start] < 1e9f || !s.room(start, hull)) continue;  // a pool with no way out: the next water that does not belong to it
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
        if (made >= 0) break;
    }
    if (made < 0) return way;
    std::vector<int> all;
    for (int c = made; c >= 0; c = back[c]) all.push_back(c);
    for (size_t i = 0; i + 1 < all.size() && way.count < Way::kMost;) {  // only the corners
        size_t k = all.size() - 1;
        while (k > i + 1 && !s.straight(all[i], all[k], kBeam)) k--;
        way.at[way.count++] = s.mid(all[i = k]);
    }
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

bool arrived(const Point& a, const Point& to, float x, float y, float speed, float length) {
    const float dx = to.x - a.x, dy = to.y - a.y, d = std::hypot(dx, dy), off = std::hypot(to.x - x, to.y - y);
    if (off < 2.5f) return true;
    const float near = std::fmax(5.f, length / 3);
    if (off > near) return false;
    return speed < 1 || (d > 1 && ((to.x - x) * dx + (to.y - y) * dy) / d < 1);
}

}  // namespace boats
