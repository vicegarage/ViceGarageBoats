// Where the shop's camera stands to show one thing on the boat: a part tried on, a painted zone. No game calls here.
// Each part's place was measured from pictures (parts.h): twelve cameras round every boat, with the part and without it. So for each
// part it is known where on the boat it is, how big it is, and how much of it each of the twelve sees. The shop's camera goes to the
// one that sees most of it and has room there, along the line that camera looked: nothing of the boat stands in between.
#pragma once
#include <cmath>
#include <cstdint>

namespace sight {

constexpr float kDegree = .0174532925f;
struct Vec { float x = 0, y = 0, z = 0; };
inline Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec operator*(Vec a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float len(Vec a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }

// On the boat: cm to the right, to the bow and up from its own point; r: half its size, in dm. seen: four bits for each of the twelve
// cameras, 15 for the one that sees most of it. All 0: nowhere in particular, the whole boat is shown.
struct Focus { int16_t x, y, z; uint8_t r; uint64_t seen; };
constexpr int kViews = 12;
constexpr int seenBy(const Focus& f, int v) { return static_cast<int>(f.seen >> (4 * v) & 15); }

struct Camera { float turn, up; };  // degrees from the bow, turning left; degrees up
inline constexpr Camera kCameras[kViews] = {{0, 18}, {45, 18}, {90, 18}, {135, 18}, {180, 18}, {225, 18}, {270, 18}, {315, 18}, {45, 52}, {135, 52}, {225, 52}, {315, 52}};
// Where camera v stood when a boat of that length was measured, on the boat's own axes.
inline Vec stood(int v, float length) {
    const float a = kCameras[v].turn * kDegree, u = kCameras[v].up * kDegree, d = .72f * length + 2.2f;
    return {-std::sin(a) * std::cos(u) * d, std::cos(a) * std::cos(u) * d, .6f + std::sin(u) * d};
}
inline Vec turned(Vec a, float headingDeg) {  // from the boat's axes to the world's
    const float h = headingDeg * kDegree, s = std::sin(h), c = std::cos(h);
    return {a.x * c - a.y * s, a.x * s + a.y * c, a.z};
}

struct Shot { Vec eye, aim; float fov = 50; };  // fov: degrees, up and down
constexpr float kFov = 50, kWidest = 80, kNearest = 2.2f;
// How far away a thing of that size (m, half of it) is shown: it fills half the picture's height; never so near that nothing round it is seen.
inline float distance(float r) { return std::fmax(r / (.5f * std::tan(kFov / 2 * kDegree)), kNearest + r * .5f); }

// Which camera: free[v] m of room from the thing towards camera v. What it sees counts, how much of the distance wanted it has, and the
// light: lit[v] from 1 (with the light, looking into the garage) to -1 (against it, out of the door). hidden[v]: a part on the boat, a roof
// say, stands in between now.
inline int best(const Focus& f, float want, const float (&room)[kViews], const float* lit = nullptr, const bool* hidden = nullptr) {
    int at = -1;
    float most = 0;
    for (int v = 0; v < kViews; v++) {
        const float part = std::fmin(room[v] / want, 1.f), score = seenBy(f, v) * part * part * (lit ? 1 + .3f * lit[v] : 1) * (hidden && hidden[v] ? .3f : 1);
        if (room[v] > 1.f && score > most) most = score, at = v;
    }
    return at;
}
// The picture of a thing at `at` (world) from the direction `to` (length 1), `room` m free that way. Too near for its size, the camera
// sees wider. The menu has the left of the screen: the camera looks past the thing on that side, so that it stands right of the middle.
constexpr float kAside = .30f;  // of half the picture's width, for a screen of 16:9
inline Shot shot(Vec at, Vec to, float r, float room) {
    const float want = distance(r), d = std::fmin(want, std::fmax(room - .3f, .8f));
    Shot s;
    s.fov = std::fmin(2 * std::atan(std::tan(kFov / 2 * kDegree) * want / d) / kDegree, kWidest);
    s.eye = at + to * d;
    const float flat = std::hypot(to.x, to.y), aside = kAside * d * std::tan(s.fov / 2 * kDegree) * 16 / 9;
    // Seen from the camera (looking along -to), left is (to.y, -to.x) turned to length 1.
    s.aim = flat > .01f ? at + Vec{-to.y / flat, to.x / flat, 0} * -aside : at;
    return s;
}
// Between two pictures, t from 0 to 1: round the boat (middle: a point on it), not through it.
inline Shot between(const Shot& a, const Shot& b, Vec middle, float t) {
    const float k = t <= 0 ? 0 : t >= 1 ? 1 : t * t * (3 - 2 * t);
    const Vec p = a.eye - middle, q = b.eye - middle;
    float turn = std::atan2(q.y, q.x) - std::atan2(p.y, p.x);
    while (turn > 3.14159265f) turn -= 6.2831853f;
    while (turn < -3.14159265f) turn += 6.2831853f;
    const float r0 = std::hypot(p.x, p.y), r1 = std::hypot(q.x, q.y), hump = std::sin(3.14159265f * k) * std::fabs(turn) / 3.14159265f;
    const float w = std::atan2(p.y, p.x) + turn * k, r = r0 + (r1 - r0) * k + hump * 1.2f;
    Shot s;
    s.eye = {middle.x + std::cos(w) * r, middle.y + std::sin(w) * r, a.eye.z + (b.eye.z - a.eye.z) * k + hump * .8f};
    s.aim = a.aim + (b.aim - a.aim) * k;
    s.fov = a.fov + (b.fov - a.fov) * k;
    return s;
}
struct Turn { float pitch, yaw; };  // radians, as the game's cameras take them
inline Turn towards(Vec eye, Vec aim) {
    const Vec d = aim - eye;
    return {std::atan2(d.z, std::hypot(d.x, d.y)), std::atan2(-d.x, d.y)};
}

}  // namespace sight
