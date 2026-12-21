// The game's boats and jet skis: their items, sorted. The game itself said which of its vehicles these are (IS_THIS_MODEL_A_BOAT).
#pragma once
#include <cstdint>

#include "sizes.h"

namespace boats {

struct Kind {
    uint32_t item, model;  // model: the game's 32-bit number for it, as in a saved vehicle's look
    bool jetski, keeps;    // keeps: can be registered. Not the police's and the coast guard's, nor the inflatables
    float length, width;   // metres, the game's own measure of the model; 0: not asked, it can't be registered
    constexpr sizes::Size size() const { return sizes::of(length, width); }
};
inline constexpr Kind kKinds[] = {
    {0x0603C0BF, 0x713D7D65, false, false, 0, 0},  // rhode
    {0x090E2137, 0xC60ABEAD, false, true, 9.83f, 3.61f},  // squalo
    {0x0CB77BDC, 0xBFDDB0A5, false, false, 0, 0},  // coastguard
    {0x114F2E01, 0x9A7BBCDF, false, true, 10.50f, 3.45f},  // speeder700gt
    {0x12FE6320, 0x97694636, false, true, 25.70f, 7.65f},  // fortune
    {0x1499747F, 0xB80CAAC0, true, true, 3.71f, 1.36f},  // seashark
    {0x183E006D, 0x6A4CE228, false, true, 17.83f, 5.01f},  // seaenchantress
    {0x188EADB9, 0x015A4C8B, false, true, 6.31f, 3.30f},  // airgator
    {0x20BEDDD0, 0xB3B0865A, false, true, 25.63f, 7.16f},  // dibnah
    {0x2AA39613, 0xDB12A428, false, false, 0, 0},  // inflatabletowring
    {0x34483CAE, 0x7F3A646F, true, true, 2.97f, 1.31f},  // azure
    {0x3699E536, 0x5F84AF02, false, true, 16.59f, 4.47f},  // marquis
    {0x38535C4C, 0xA42ED8F0, false, true, 61.07f, 15.87f},  // flatdeck
    {0x4100255F, 0x9188C58F, false, true, 7.99f, 3.08f},  // dinghy
    {0x483A9B33, 0x7E85FC82, false, false, 0, 0},  // dinghy
    {0x4D6DE464, 0x0556E443, false, true, 6.50f, 2.31f},  // skivvy
    {0x523624C2, 0xB118205B, false, true, 7.57f, 3.01f},  // tao
    {0x559DCCA3, 0x0A923438, false, true, 6.50f, 2.31f},  // skivvy
    {0x64E480BD, 0x52233AA7, false, true, 15.84f, 5.13f},  // torlan
    {0x70695C3F, 0x2593B834, false, false, 0, 0},  // inflatableflamingo
    {0x817B35AF, 0x3AA11345, false, true, 10.73f, 3.07f},  // nepa
    {0x86C1DB22, 0x4B80236A, false, true, 13.23f, 4.86f},  // hemming
    {0x8EC6F5C1, 0x1091A202, false, true, 10.31f, 3.48f},  // seacab
    {0x9ACF6D9C, 0x7352BF49, false, true, 15.60f, 5.05f},  // rhode
    {0xAC74C599, 0xC7373323, false, true, 11.87f, 3.70f},  // shasa
    {0xADBF6A2C, 0x40419174, false, true, 24.94f, 9.01f},  // cretacean
    {0xB454E4A5, 0x6E7BB6C7, false, false, 0, 0},  // coastguard
    {0xB624A8E8, 0xB1B1F166, false, true, 12.84f, 2.85f},  // clarion
    {0xBA7D8B65, 0xBECE1B79, false, true, 21.02f, 8.70f},  // calder
    {0xBAEB4025, 0xDDAB84B2, false, true, 3.24f, 0.90f},  // kayak
    {0xC40F1449, 0xBCA08D5A, true, true, 3.66f, 1.46f},  // sedna
    {0xCED71527, 0xBEA7203B, false, true, 6.31f, 3.30f},  // airgator
    {0xD7BEA08E, 0xC8BF48A5, false, true, 28.00f, 7.74f},  // yakuruna
    {0xDC91EBD7, 0x33529661, false, true, 29.87f, 11.44f},  // pontoon
    {0xDD431655, 0x1518755B, false, true, 5.96f, 2.36f},  // bombora
    {0xE2D35A72, 0xA7181C8F, false, true, 16.53f, 4.21f},  // blade500
    {0xE4CBF4DE, 0x4F16D5EA, false, true, 8.39f, 2.84f},  // lurepredator
    {0xF193D8B3, 0x24746B27, false, true, 8.39f, 2.84f},  // lurepredator
};
inline constexpr int kCount = sizeof(kKinds) / sizeof(kKinds[0]);

const Kind* byItem(uint32_t item);    // null: no boat
const Kind* byModel(uint32_t model);  // the first of that model that can be registered, else any of it

}  // namespace boats
