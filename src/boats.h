// The game's boats and jet skis: their items, sorted. The game itself said which of its vehicles these are (IS_THIS_MODEL_A_BOAT).
#pragma once
#include <cstdint>

namespace boats {

struct Kind {
    uint32_t item, model;  // model: the game's 32-bit number for it, as in a saved vehicle's look
    bool jetski, keeps;    // keeps: can be registered. Not the police's and the coast guard's, nor the inflatables
};
inline constexpr Kind kKinds[] = {
    {0x0603C0BF, 0x713D7D65, false, false},  // rhode
    {0x090E2137, 0xC60ABEAD, false, true},  // squalo
    {0x0CB77BDC, 0xBFDDB0A5, false, false},  // coastguard
    {0x114F2E01, 0x9A7BBCDF, false, true},  // speeder700gt
    {0x12FE6320, 0x97694636, false, true},  // fortune
    {0x1499747F, 0xB80CAAC0, true, true},  // seashark
    {0x183E006D, 0x6A4CE228, false, true},  // seaenchantress
    {0x188EADB9, 0x015A4C8B, false, true},  // airgator
    {0x20BEDDD0, 0xB3B0865A, false, true},  // dibnah
    {0x2AA39613, 0xDB12A428, false, false},  // inflatabletowring
    {0x34483CAE, 0x7F3A646F, true, true},  // azure
    {0x3699E536, 0x5F84AF02, false, true},  // marquis
    {0x38535C4C, 0xA42ED8F0, false, true},  // flatdeck
    {0x4100255F, 0x9188C58F, false, true},  // dinghy
    {0x483A9B33, 0x7E85FC82, false, false},  // dinghy
    {0x4D6DE464, 0x0556E443, false, true},  // skivvy
    {0x523624C2, 0xB118205B, false, true},  // tao
    {0x559DCCA3, 0x0A923438, false, true},  // skivvy
    {0x64E480BD, 0x52233AA7, false, true},  // torlan
    {0x70695C3F, 0x2593B834, false, false},  // inflatableflamingo
    {0x817B35AF, 0x3AA11345, false, true},  // nepa
    {0x86C1DB22, 0x4B80236A, false, true},  // hemming
    {0x8EC6F5C1, 0x1091A202, false, true},  // seacab
    {0x9ACF6D9C, 0x7352BF49, false, true},  // rhode
    {0xAC74C599, 0xC7373323, false, true},  // shasa
    {0xADBF6A2C, 0x40419174, false, true},  // cretacean
    {0xB454E4A5, 0x6E7BB6C7, false, false},  // coastguard
    {0xB624A8E8, 0xB1B1F166, false, true},  // clarion
    {0xBA7D8B65, 0xBECE1B79, false, true},  // calder
    {0xBAEB4025, 0xDDAB84B2, false, true},  // kayak
    {0xC40F1449, 0xBCA08D5A, true, true},  // sedna
    {0xCED71527, 0xBEA7203B, false, true},  // airgator
    {0xD7BEA08E, 0xC8BF48A5, false, true},  // yakuruna
    {0xDC91EBD7, 0x33529661, false, true},  // pontoon
    {0xDD431655, 0x1518755B, false, true},  // bombora
    {0xE2D35A72, 0xA7181C8F, false, true},  // blade500
    {0xE4CBF4DE, 0x4F16D5EA, false, true},  // lurepredator
    {0xF193D8B3, 0x24746B27, false, true},  // lurepredator
};
inline constexpr int kCount = sizeof(kKinds) / sizeof(kKinds[0]);

const Kind* byItem(uint32_t item);    // null: no boat
const Kind* byModel(uint32_t model);  // the first of that model that can be registered, else any of it

}  // namespace boats
