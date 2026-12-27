// How each boat lies in still water by itself: its own point over the water, in metres, and how much its bow is up, in degrees. Measured in the game (2026-12-26,
// in the basin at Piers on a sea calmed to glass, the player at the wheel). The shop holds a boat in the water like that.
#pragma once
#include <cstdint>

namespace floats {
struct Lie { uint64_t model; float up, pitch; };
inline constexpr Lie kLies[] = {
    {0x1894B0C683E7E218ull, .27f, -1.1f},  // squalo
    {0xEED924E131E0F119ull, -.09f, .9f},  // speeder700gt
    {0x32C29D59D28ACF7Aull, -.44f, -.1f},  // nepa
    {0x14B868D41CBF2B96ull, -.30f, .3f},  // fortune
    {0x1D607A69053F1E1Dull, -.46f, .6f},  // seaenchantress
    {0x10880FEC5B245C35ull, .09f, .1f},  // airgator
    {0x253F459366E7DC59ull, -.03f, .2f},  // dibnah
    {0x56A1339AB42CC155ull, -.29f, .1f},  // azure
    {0xBACEFD457E065833ull, .02f, -.6f},  // marquis
    {0xC5BD523449A93C6Full, -.40f, -.5f},  // flatdeck
    {0xCA0D7CD291657C2Aull, -.12f, -1.3f},  // dinghy
    {0xAF87F68524660D3Cull, .11f, -.3f},  // skivvy
    {0xFA7E8F53297907DCull, .19f, -.3f},  // tao
    {0x132AA45AE110FEDBull, -.26f, -.0f},  // torlan
    {0x743D62FABE07D567ull, .23f, 1.0f},  // hemming
    {0x00408EADCA42BEF4ull, .10f, -.1f},  // seacab
    {0x9B5FFA9D722EF2D7ull, .64f, .4f},  // rhode
    {0x59428F74A4FF74E6ull, -.25f, -1.7f},  // shasa
    {0xEB823EA1DAEE0460ull, -.17f, -.8f},  // cretacean
    {0xE8C66FF6F335D9C2ull, -.12f, 2.3f},  // clarion
    {0x590417B30B283C70ull, .03f, 1.2f},  // kayak
    {0x5C11A6E01395A464ull, -.16f, -1.0f},  // sedna
    {0x13BE53D008CE965Full, -.34f, -1.0f},  // yakuruna
    {0x786497C08FD081F8ull, -1.11f, .1f},  // pontoon
    {0xC82C4ABAAC7897A2ull, -.03f, .1f},  // bombora
    {0x0AF5430C4343839Eull, -.03f, .5f},  // blade500
    {0x4788466D317AC90Cull, -.29f, -1.4f},  // lurepredator
    {0x22E9AE3CD4DC5EFFull, -.18f, -2.0f},  // seashark
    {0x7929BE798B1D0469ull, .65f, -.1f},  // calder
};
constexpr const Lie* of(uint64_t model) {
    for (const Lie& l : kLies)
        if (l.model == model) return &l;
    return nullptr;
}
}  // namespace floats
