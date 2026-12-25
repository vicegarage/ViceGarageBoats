// How fast each boat is, for the card in the shop: measured in the game at full throttle on calmed open water, as made and with every upgrade on,
// not taken from its data (docs/traces/2026-12-24_boatspeed, made by makestats.py: don't edit the table by hand). No game calls here.
#pragma once
#include <cstdint>

#include "upgrades.h"

namespace stats {
// top: m/s it reaches; pull: how fast it gets away, m/s a second over its first three seconds. Each as made, and with every upgrade.
struct Measured { uint32_t model; float top, topAll, pull, pullAll; };
inline constexpr Measured kBoats[] = {
    {0x83E7E218, 23.2f, 28.7f, 8.83f, 13.17f},  // squalo
    {0x31E0F119, 43.4f, 52.6f, 14.41f, 14.48f},  // speeder700gt
    {0x1CBF2B96, 11.5f, 14.6f, 6.02f, 7.13f},  // fortune
    {0xD4DC5EFF, 24.7f, 27.4f, 8.30f, 10.03f},  // seashark
    {0x053F1E1D, 16.2f, 20.7f, 5.69f, 6.31f},  // seaenchantress
    {0x5B245C35, 29.9f, 40.7f, 13.27f, 16.11f},  // airgator
    {0x66E7DC59, 14.4f, 14.4f, 2.85f, 3.07f},  // dibnah
    {0xB42CC155, 21.2f, 22.9f, 9.62f, 11.11f},  // azure
    {0x7E065833, 6.5f, 6.5f, 2.32f, 2.32f},  // marquis
    {0x91657C2A, 25.2f, 31.6f, 11.84f, 14.75f},  // dinghy
    {0x24660D3C, 17.2f, 22.5f, 7.63f, 10.74f},  // skivvy
    {0x297907DC, 21.3f, 26.9f, 8.91f, 11.71f},  // tao
    {0xE110FEDB, 20.4f, 25.5f, 8.11f, 11.31f},  // torlan
    {0xD28ACF7A, 29.9f, 37.0f, 7.91f, 8.86f},  // nepa
    {0xBE07D567, 17.2f, 22.3f, 4.44f, 4.97f},  // hemming
    {0xCA42BEF4, 11.5f, 11.8f, 2.54f, 2.69f},  // seacab
    {0x722EF2D7, 29.2f, 37.5f, 13.73f, 15.33f},  // rhode
    {0xA4FF74E6, 19.6f, 24.7f, 8.72f, 12.17f},  // shasa
    {0xF335D9C2, 43.9f, 53.5f, 12.99f, 13.65f},  // clarion
    {0x8B1D0469, 12.7f, 16.5f, 3.86f, 5.46f},  // calder
    {0x0B283C70, 3.9f, 3.9f, 1.06f, 1.06f},  // kayak
    {0x1395A464, 22.5f, 25.8f, 10.27f, 10.27f},  // sedna
    {0x08CE965F, 17.4f, 21.0f, 5.16f, 6.88f},  // yakuruna
    {0xAC7897A2, 21.5f, 26.2f, 5.92f, 9.70f},  // bombora
    {0x4343839E, 52.3f, 70.1f, 20.35f, 23.68f},  // blade500
    {0x317AC90C, 26.0f, 33.5f, 9.72f, 12.90f},  // lurepredator
};
// What a unit of power and a percent of top speed each do to the two, of what all upgrades together do (from the steps in between, nine boats).
constexpr float kTopByPower = 0, kTopByPercent = 1.f / 24, kPullByPower = 0.68f, kPullByPercent = 0.32f / 24;
constexpr const Measured* find(uint32_t model) {
    for (const Measured& m : kBoats)
        if (m.model && m.model == model) return &m;
    return nullptr;
}
struct Speed { float top = 0, pull = 0; };
constexpr Speed of(uint32_t model, const upgrades::Levels& l) {
    const upgrades::Effect e = upgrades::effectOf(l);
    const Measured* m = find(model);
    if (!m) return {};
    return {m->top + (m->topAll - m->top) * (kTopByPower * (e.power - 1) + kTopByPercent * e.topSpeed),
            m->pull + (m->pullAll - m->pull) * (kPullByPower * (e.power - 1) + kPullByPercent * e.topSpeed)};
}
// Whether upgrades do anything for it, more than one run differs from the next: a kayak has no engine, and the Dibnah, Marquis and Seacab were as slow with
// everything on (three runs each).
constexpr bool gains(uint32_t model) {
    const Measured* m = find(model);
    return !m || m->topAll > m->top * 1.04f || m->pullAll > m->pull * 1.1f;
}
// The bars, 0 to 100: the best of all boats with everything on it fills them.
constexpr float kTopFull = 70.1f, kPullFull = 23.7f;
constexpr int bar(float v, float full) { return v <= 0 ? 0 : v >= full ? 100 : static_cast<int>(v / full * 100 + .5f); }
constexpr int mph(float ms) { return static_cast<int>(ms * 2.23694f + .5f); }
}  // namespace stats
