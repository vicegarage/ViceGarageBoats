// The rules for bringing a boat by road: where near the player the truck can stop with its trailer, where on the same road it starts unseen, and what
// is done when something goes wrong on the way. No game calls here: World is the game, or a made-up one in the test. Angles are radians, 0 north, turning left.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

#include "stands.h"

namespace road {

constexpr float kPi = 3.14159265f;
constexpr float kNearest = 9, kReach = 75;         // m from the player to where the truck stops
constexpr float kShortest = 90, kLongest = 230;    // m of road from where it starts to there
constexpr float kFarInSight = 170;                 // m: when the player sees all of the road, it starts at least that far off
constexpr float kDrop = 35;                         // m: the truck standing that near the player is near enough
constexpr float kSettled = 3;                      // s it stands as near as a road goes, further off than that, before the drop begins there
constexpr float kPatience = 180;                   // s the driver waits for a player who is further off than kReach

struct Point { float x = 0, y = 0, z = 0; };
inline float turned(float a) { return std::remainder(a, 2 * kPi); }  // -pi to pi
inline Point ahead(float h) { return {-std::sin(h), std::cos(h), 0}; }
inline Point right(float h) { return {std::cos(h), std::sin(h), 0}; }
inline Point go(const Point& p, float h, float along, float aside = 0) {
    const Point f = ahead(h), r = right(h);
    return {p.x + f.x * along + r.x * aside, p.y + f.y * along + r.y * aside, p.z};
}
inline float apart(const Point& a, const Point& b) { return std::hypot(a.x - b.x, a.y - b.y); }

struct Box { Point mid; float heading = 0, halfLength = 0, halfWidth = 0; };
inline bool meet(const Box& a, const Box& b) {
    if (std::fabs(a.mid.z - b.mid.z) > 4) return false;
    const float dx = b.mid.x - a.mid.x, dy = b.mid.y - a.mid.y;
    for (const float h : {a.heading, a.heading + kPi / 2, b.heading, b.heading + kPi / 2}) {  // a line between them along one of their sides
        const Point u = ahead(h);
        const auto reach = [&](const Box& o) {
            const Point f = ahead(o.heading), r = right(o.heading);
            return std::fabs(f.x * u.x + f.y * u.y) * o.halfLength + std::fabs(r.x * u.x + r.y * u.y) * o.halfWidth;
        };
        if (std::fabs(dx * u.x + dy * u.y) > reach(a) + reach(b)) return false;
    }
    return true;
}

// The truck with its trailer: how far it reaches from the truck's own point.
struct Rig { float ahead = 0, behind = 0, width = 0; };
struct Place { Point at; float heading = 0; };  // of the truck
inline Box boxOf(const Place& p, const Rig& r) { return {go(p.at, p.heading, (r.ahead - r.behind) / 2), p.heading, (r.ahead + r.behind) / 2, r.width / 2}; }
constexpr float kTruckAhead = 3.9f, kHook = 3.6f;  // the Bison 3800: its front, its hook behind its own point (measured 2026-12-25)
// boatBack: how far the boat's stern is behind the trailer's own point
inline Rig rigFor(int trailer, float boatBack, float width = 2.6f) {
    const stands::Ends& e = stands::kTrailerY[trailer];
    return {kTruckAhead, kHook + e.high + std::fmax(-e.low, boatBack), std::fmax(width, 2.6f)};
}

struct World {
    // The place on the roads nearest to there, and the way the traffic goes on it; where it goes both ways, the way that leads off from `from`.
    virtual bool node(const Point& from, Point& at, float& heading) const = 0;
    virtual bool curb(const Point& p, float heading, Point& at) const = 0;  // the right edge of the road there, for who drives that way
    virtual bool busy(const Point& p) const = 0;                            // a highway or a through road: a trailer there is in the way
    virtual bool solid(const Point& p) const = 0;                           // something stands there: a wall, a post
    virtual bool taken(const Box& b) const = 0;                             // a vehicle stands in there
    virtual bool seen(const Point& p, float radius) const = 0;
    virtual ~World() = default;
};

// The truck at the right curb beside a place on the road, when its trailer has room behind it: the road is straight and free that far.
inline bool stand(const World& w, const Point& node, float heading, const Rig& rig, Place& out) {
    Point edge;
    const Point r = right(heading);
    const auto beside = [&](const Point& p) { return (p.x - node.x) * r.x + (p.y - node.y) * r.y; };
    if (!w.curb(node, heading, edge)) return false;
    const float half = beside(edge);
    if (half < 1.8f || half > 25) return false;
    out = {go(node, heading, 0, half - rig.width / 2 - .25f), heading};
    out.at.z = edge.z;
    if (w.taken(boxOf(out, rig))) return false;
    for (float s = -rig.behind; s <= rig.ahead + 2.9f; s += 3) {
        const Point p = go(node, heading, s);
        if (!w.curb(p, heading, edge) || std::fabs(beside(edge) - half) > 1.2f || std::fabs(edge.z - out.at.z) > 2.5f) return false;
        for (const float a : {-1.f, 0.f, 1.f})
            if (Point q = go(out.at, heading, s, a * (rig.width / 2 - .2f)); q.z = edge.z, w.solid(q)) return false;
    }
    return true;
}
// Whether traffic goes that way there.
inline bool leads(const World& w, const Point& node, float heading) {
    Point at;
    float h = 0;
    return w.node(go(node, heading, -3), at, h) && apart(at, node) < 6 && std::fabs(turned(h - heading)) < .8f;
}
// The next place back on the road that leads to p, for who arrives there with that heading: straight back rather than round a corner.
inline bool back(const World& w, const Point& p, float heading, Point& at, float& h) {
    for (const float step : {10.f, 20.f, 35.f})
        for (const float turn : {0.f, .45f, -.45f, .9f, -.9f, 1.4f, -1.4f}) {
            const Point q = go(p, heading + turn, -step);
            if (!w.node(q, at, h) || apart(at, p) < 5 || apart(at, q) > step * .8f || std::fabs(at.z - p.z) > 4) continue;
            const float to = std::atan2(-(p.x - at.x), p.y - at.y);  // from there to p
            Point same;
            if (std::fabs(turned(to - heading - turn)) > .8f || !w.node(go(at, to, -3), same, h) || apart(same, at) > 1 || std::fabs(turned(h - to)) > .8f) continue;
            return true;
        }
    return false;
}
enum class Why { none, noRoad, noRoom, noWay };
struct Plan { bool found = false; Why why = Why::noRoad; Place start, stop; float way = 0; };

// The places on the roads round the player, the nearest first.
inline std::vector<Point> nodesBy(const World& w, const Point& player) {
    std::vector<Point> nodes;
    for (const float r : {0.f, 14.f, 26.f, 38.f, 50.f, 62.f})
        for (int k = 0; k < (r > 0 ? 12 : 1); k++) {
            Point at;
            float h = 0;
            if (!w.node(go(player, k * kPi / 6, r), at, h) || std::fabs(at.z - player.z) > 12 || apart(at, player) > kReach) continue;
            bool known = false;
            for (const Point& p : nodes) known |= apart(p, at) < 1;
            if (!known) nodes.push_back(at);
        }
    std::sort(nodes.begin(), nodes.end(), [&](const Point& a, const Point& b) { return apart(a, player) < apart(b, player); });
    std::stable_partition(nodes.begin(), nodes.end(), [&](const Point& p) { return !w.busy(p); });  // rather a few steps further than on a highway
    return nodes;
}
// Where the truck, on its way already, stops for a player who has gone on: of the two sides of a road the one that leads on from where it comes from.
inline bool stopNear(const World& w, const Point& player, const Point& from, const Rig& rig, Place& out) {
    for (const Point& node : nodesBy(w, player)) {
        Point same;
        float along = 0;
        if (!w.node(go(node, 0, .5f), same, along)) continue;
        const Point f = ahead(along);
        if (f.x * (node.x - from.x) + f.y * (node.y - from.y) < 0) along = turned(along + kPi);
        for (const float h : {along, turned(along + kPi)})
            if (leads(w, node, h) && stand(w, node, h, rig, out) && apart(out.at, player) >= kNearest && apart(out.at, player) <= kReach) return true;
    }
    return false;
}

inline Plan plan(const World& w, const Point& player, const Rig& rig) {
    const std::vector<Point> nodes = nodesBy(w, player);
    Plan best;
    if (!nodes.empty()) best.why = Why::noRoom;
    for (const Point& node : nodes) {
        Point same;
        float along = 0;
        if (!w.node(go(node, 0, .5f), same, along)) continue;
        for (const float h : {along, turned(along + kPi)}) {
            Place stop;
            if (!leads(w, node, h) || !stand(w, node, h, rig, stop) || apart(stop.at, player) < kNearest || apart(stop.at, player) > kReach) continue;
            if (best.why == Why::noRoom) best.why = Why::noWay;
            Point p = node;
            float heading = h, way = 0;
            for (int n = 0; n < 60 && way < kLongest; n++) {
                Point at;
                float next = 0;
                if (!back(w, p, heading, at, next)) break;
                way += apart(p, at), p = at, heading = next;
                const bool hidden = !w.seen(p, rig.behind);
                if (way < (hidden ? kShortest : kFarInSight) || apart(p, player) < kShortest * .6f) continue;
                Place start;
                if (!stand(w, p, heading, rig, start)) continue;
                const Plan now{true, Why::none, start, stop, way};
                if (hidden) return now;
                if (!best.found) best = now;
            }
        }
    }
    return best;
}

// What becomes of it, asked all the time.
struct Seen {
    enum State { driving, waiting } state;
    bool driver, truck, boat;  // she drives and is alive; the truck runs; the boat is there
    float away;                // m from the truck to the player
    float since, still;        // s in this state; s since it last moved
    bool onScreen;
    float gone = 0;            // m the player has gone since the place to stop was looked for
};
enum class Do {
    goOn,
    stopHere,    // she can't get nearer: she waits for the player where she is
    follow,      // a new place to stop, nearer to where the player is now
    later,       // the player is far off: taken away, and brought to where they stop
    unhook,      // the trailer is let go here, and she drives off
    giveUpHere,  // let go, and what is left of truck and driver goes to the world
    takeBack,    // all of it goes, the boat to its berth
    again,       // taken away and brought anew
};
inline Do next(const Seen& s) {
    if (!s.boat) return Do::takeBack;
    if (!s.driver || !s.truck) return s.away > 600 ? Do::takeBack : Do::giveUpHere;
    if (s.away > 600) return Do::later;
    if (s.state == Seen::waiting) return s.away < kDrop || (s.away < kReach && s.since > kSettled) || s.since > kPatience ? Do::unhook : s.away > kReach + 15 ? Do::follow : Do::goOn;
    if (s.away < kDrop && s.still > 3) return Do::stopHere;
    if (s.gone > 30) return Do::follow;
    if (s.away < kReach && s.still > 15) return Do::stopHere;
    if (s.still < 25 && s.since < 240) return Do::goOn;
    return !s.onScreen || s.still > 90 ? Do::again : Do::goOn;
}

}  // namespace road
