// What a boat stands on in a shop's garage, and where: on the trailer the game hitches it to, on boat stands, or on the floor. No game calls here.
#pragma once
#include <cmath>
#include <cstdint>
#include "shops.h"

namespace stands {

// The game's own hitch points: where a boat's own point is, ahead of its trailer's and above it, when the game has hitched the two (measured
// 2026-12-24). The boat only stands there, it isn't hitched: a hitched boat can't be taken off again, and its engine and lights stay off.
struct Hitch { uint64_t boat; int trailer; float ahead, up; };
inline constexpr Hitch kHitches[] = {
    {0xC82C4ABAAC7897A2ull, 0, -.63f, .03f},    // Bombora
    {0xFA7E8F53297907DCull, 0, -1.55f, .35f},   // Tao
    {0xCA0D7CD291657C2Aull, 0, -1.65f, .20f},   // Como
    {0xAF87F68524660D3Cull, 0, -.42f, .22f},    // Skivvy
    {0x1894B0C683E7E218ull, 1, -.70f, .60f},    // Squalo
    {0x4788466D317AC90Cull, 1, -1.10f, -.05f},  // Lure Predator
    {0x32C29D59D28ACF7Aull, 1, -2.30f, -.07f},  // Nepa
    {0xEED924E131E0F119ull, 2, -3.33f, .18f},   // 700 GT
    {0xE8C66FF6F335D9C2ull, 2, -3.43f, .12f},   // Clarion
    {0x9B5FFA9D722EF2D7ull, 3, -4.00f, .90f},   // Rhode
    {0x0AF5430C4343839Eull, 3, -5.00f, .20f},   // 500
    {0x22E9AE3CD4DC5EFFull, 4, -.81f, -.36f},   // Hydroblast
    {0x5C11A6E01395A464ull, 4, -.81f, -.36f},   // Sedna
    {0x56A1339AB42CC155ull, 4, -.54f, -.52f},   // Azure
    {0x590417B30B283C70ull, 4, -.85f, -.20f},   // Kayak
};
constexpr const Hitch* hitchOf(uint64_t model) {
    for (const Hitch& h : kHitches)
        if (h.boat == model) return &h;
    return nullptr;
}
struct Ends { float low, high; };
inline constexpr Ends kTrailerY[] = {{-3.66f, 3.69f}, {-5.21f, 3.57f}, {-7.83f, 3.57f}, {-9.39f, 3.56f}, {-2.48f, 2.48f}};  // of shops::kTrailers, along them
constexpr float kWheels = 1.15f;  // a trailer's own point is that high above its wheels

// Boats that fit the garage and that the game hitches to no trailer stand on the game's own boat stands and keel blocks (the user, 2026-12-25).
constexpr int kStand = 0, kBlock = 1;
inline constexpr uint64_t kProps[] = {0x49C71615FBAF8358ull /* prop_am_ship_stand_01a */, 0x60069C1245868495ull /* prop_am_ship_keelblock_01b */};  // not 02a, the wooden one: made on the floor, it is not in the hall's room and not seen from in there
inline constexpr float kPropTop[] = {1.258f, 1.269f};  // m, as the game has them; made larger or smaller so that they end at the hull
struct Support { int what; float right, ahead, hull; };  // hull: how high the hull's underside is there, from the boat's own point (measured 2026-12-25)
inline constexpr Support kSupports[] = {
    // Seacab: a catamaran, blocks under both hulls
    {kBlock, 1, -3.7f, -.44f}, {kBlock, -1, -3.7f, -.44f}, {kBlock, 1, -.2f, -.44f}, {kBlock, -1, -.2f, -.44f}, {kBlock, 1, 3.3f, -.44f}, {kBlock, -1, 3.3f, -.44f},
    {kStand, 1.35f, -2, -.35f}, {kStand, -1.35f, -2, -.35f}, {kStand, 1.35f, 1.6f, -.35f}, {kStand, -1.35f, 1.6f, -.35f},
    // Shasa
    {kBlock, 0, -2.9f, -.73f}, {kBlock, 0, -.4f, -.74f}, {kBlock, 0, 2.1f, -.73f},
    {kStand, 1.25f, -2.7f, -.21f}, {kStand, -1.25f, -2.7f, -.21f}, {kStand, 1.25f, -.3f, -.18f}, {kStand, -1.25f, -.3f, -.18f}, {kStand, 1.1f, 2.1f, -.06f}, {kStand, -1.1f, 2.1f, -.06f},
    // '85 Hemming
    {kBlock, 0, -4.35f, -1.50f}, {kBlock, 0, -1.35f, -1.26f}, {kBlock, 0, 1.65f, -.99f},
    {kStand, 1.3f, -3.35f, -.37f}, {kStand, -1.3f, -3.35f, -.37f}, {kStand, 1.2f, -.35f, -.31f}, {kStand, -1.2f, -.35f, -.31f}, {kStand, 1, 1.65f, -.24f}, {kStand, -1, 1.65f, -.24f},
    // Torlan
    {kBlock, 0, -4.25f, -.83f}, {kBlock, 0, -1.25f, -.83f}, {kBlock, 0, 2, -.81f},
    {kStand, 1.7f, -3.3f, -.39f}, {kStand, -1.7f, -3.3f, -.39f}, {kStand, 1.7f, -.3f, -.23f}, {kStand, -1.7f, -.3f, -.23f}, {kStand, 1.5f, 2.3f, -.13f}, {kStand, -1.5f, 2.3f, -.13f},
};
struct OnStands { uint64_t boat; float up; int first, count; };  // up: the boat's own point above the floor
inline constexpr OnStands kOnStands[] = {
    {0x00408EADCA42BEF4ull, 1.25f, 0, 10},  // Seacab
    {0x59428F74A4FF74E6ull, 1.55f, 10, 9},  // Shasa
    {0x743D62FABE07D567ull, 2.49f, 19, 9},  // '85 Hemming: 0.54 m lower by hand (views.h)
    {0x132AA45AE110FEDBull, 1.65f, 28, 9},  // Torlan
};
constexpr const OnStands* onStands(uint64_t model) {
    for (const OnStands& s : kOnStands)
        if (s.boat == model) return &s;
    return nullptr;
}

enum class On { water, trailer, floor, stands };
struct Hand { float along = 0, aside = 0, up = 0, turn = 0, boatAlong = 0, boatUp = 0; };  // moved by hand (views.h): m, degrees
struct Spot { float x, y, z; };
struct Place {
    On on = On::water;
    int trailerKind = -1;  // of shops::kTrailers; under the floor and unseen where the boat does not stand on it
    Spot boat{}, trailer{};
    float heading = 0;     // of both, degrees
    float along = 0;       // how far along the garage it all stands, without what was moved by hand: the camera goes with it
};
// Along and across the garage the boat is where the middle of a trailer of its length puts it (shops::standIn), moved by hand or not. The trailer
// comes under it at the hitch point; its wheels stay on the floor, so up and boatUp move only boats that aren't in the hitch table.
inline Place placeIn(const shops::Garage& g, uint64_t model, float yLow, float yHigh, float zLow, float zHigh, const Hand& hand) {
    const shops::OnTrailer t = shops::trailerFor(model, yHigh - yLow, zLow, zHigh);
    if (t.trailer < 0) return {};
    const bool floor = shops::onFloor(model);
    const Ends& e = kTrailerY[t.trailer];
    const shops::Stand s = floor ? shops::standIn(g, yLow, yHigh + shops::kWinch, yLow, yHigh) : shops::standIn(g, e.low, e.high, yLow, yHigh);
    if (!s.fits) return {};
    constexpr float kDegree = 3.14159265f / 180;
    const Hitch* hitch = hitchOf(model);
    const OnStands* on = onStands(model);
    const float h = g.heading * kDegree, along = s.trailer + hand.along, k = (g.heading + hand.turn) * kDegree, ahead = s.boat - s.trailer + hand.boatAlong;
    const float x = g.x - std::sin(h) * along + std::cos(h) * hand.aside, y = g.y + std::cos(h) * along + std::sin(h) * hand.aside;
    Place p;
    p.on = on ? On::stands : floor ? On::floor : On::trailer;
    p.trailerKind = hitch ? hitch->trailer : t.trailer;
    p.heading = g.heading + hand.turn, p.along = s.trailer;
    p.boat = {x - std::sin(k) * ahead, y + std::cos(k) * ahead, 0};
    p.trailer = {x, y, g.floor + kWheels + (hitch ? 0 : hand.up)};
    if (hitch) p.trailer.x = p.boat.x + std::sin(k) * hitch->ahead, p.trailer.y = p.boat.y - std::cos(k) * hitch->ahead, p.boat.z = p.trailer.z + hitch->up;
    else p.boat.z = hand.up + hand.boatUp + (on ? g.floor + on->up : floor ? g.floor - zLow + .02f : g.floor + kWheels + t.above);
    return p;
}
struct Prop { Spot at; float scale; };
inline Prop propFor(const shops::Garage& g, const Place& p, const Support& u) {
    const float k = p.heading * 3.14159265f / 180;
    return {{p.boat.x + std::cos(k) * u.right - std::sin(k) * u.ahead, p.boat.y + std::sin(k) * u.right + std::cos(k) * u.ahead, g.floor}, (p.boat.z + u.hull - g.floor) / kPropTop[u.what]};
}

}  // namespace stands
