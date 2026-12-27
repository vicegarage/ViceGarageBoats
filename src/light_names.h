// What the choices of a boat's light pages are called on that boat, and which are not offered there: every one looked at in the dark (2026-12-26). The same choice
// has another colour on another boat, some do nothing on some boats, and with nothing chosen most boats burn the lights they were made with. Test: tests/worn_test.cpp.
#pragma once
#include <cstdint>

// item 0: what the slot shows with nothing in it. name null: not offered, "like" says which choice of that page it looks like (0: the empty slot).
struct LightOn { uint32_t model, slot, item; const char* name; uint32_t like; };
inline constexpr LightOn kLightsOn[] = {
    {0xC60ABEAD, 0xCD9DE464, 0, "Standard", 0},  // squalo
    {0x9A7BBCDF, 0xCD9DE464, 0, "Standard", 0},  // speeder700gt
    {0x52233AA7, 0xCD9DE464, 0, "Standard", 0},  // torlan
    {0x3AA11345, 0xCD9DE464, 0, "Standard", 0},  // nepa
    {0xC7373323, 0xCD9DE464, 0, "Standard", 0},  // shasa
    {0xB1B1F166, 0xCD9DE464, 0, "Standard", 0},  // clarion
    {0xBECE1B79, 0xCD9DE464, 0, "Standard", 0},  // calder
    {0xC8BF48A5, 0xCD9DE464, 0, "Standard", 0},  // yakuruna
    {0x1518755B, 0xCD9DE464, 0, "Standard", 0},  // bombora
    {0x4F16D5EA, 0xCD9DE464, 0, "Standard", 0},  // lurepredator
    {0x24746B27, 0xCD9DE464, 0, "Standard", 0},  // lurepredator
    {0xA7181C8F, 0x3B8F9DA8, 0, "Standard", 0},  // blade500
    {0xA7181C8F, 0x3B8F9DA8, 0xEF45CACE, "Off", 0},  // blade500
    {0xA7181C8F, 0x3B8F9DA8, 0x836059C3, nullptr, 0xEF45CACE},  // blade500
    {0xA7181C8F, 0x3B8F9DA8, 0x0F00166C, nullptr, 0},  // blade500
    {0x1518755B, 0x3B8F9DA8, 0, "Standard", 0},  // bombora
    {0x1518755B, 0x3B8F9DA8, 0xEF45CACE, "Off", 0},  // bombora
    {0x1518755B, 0x3B8F9DA8, 0x836059C3, nullptr, 0xEF45CACE},  // bombora
    {0x1518755B, 0x3B8F9DA8, 0x0F00166C, nullptr, 0},  // bombora
    {0x0556E443, 0x3B8F9DA8, 0, "Standard", 0},  // skivvy
    {0x0A923438, 0x3B8F9DA8, 0, "Standard", 0},  // skivvy
    {0x0556E443, 0x3B8F9DA8, 0xEF45CACE, "Off", 0},  // skivvy
    {0x0A923438, 0x3B8F9DA8, 0xEF45CACE, "Off", 0},  // skivvy
    {0x0556E443, 0x3B8F9DA8, 0x836059C3, nullptr, 0xEF45CACE},  // skivvy
    {0x0A923438, 0x3B8F9DA8, 0x836059C3, nullptr, 0xEF45CACE},  // skivvy
    {0x0556E443, 0x3B8F9DA8, 0x0F00166C, nullptr, 0},  // skivvy
    {0x0A923438, 0x3B8F9DA8, 0x0F00166C, nullptr, 0},  // skivvy
    {0xB118205B, 0x3B8F9DA8, 0, "Standard", 0},  // tao
    {0xB118205B, 0x3B8F9DA8, 0xEF45CACE, "Off", 0},  // tao
    {0xB118205B, 0x3B8F9DA8, 0x836059C3, nullptr, 0xEF45CACE},  // tao
    {0xB118205B, 0x3B8F9DA8, 0x0F00166C, nullptr, 0},  // tao
    {0xA7181C8F, 0x3B8F9DA8, 0xD7409655, nullptr, 0xEF45CACE},  // blade500
    {0xA7181C8F, 0x3B8F9DA8, 0xEA11CC8C, nullptr, 0xEF45CACE},  // blade500
    {0x1518755B, 0x3B8F9DA8, 0xEA11CC8C, "Blue, Hull", 0},  // bombora
    {0x0556E443, 0x3B8F9DA8, 0xEA11CC8C, nullptr, 0},  // skivvy
    {0x0A923438, 0x3B8F9DA8, 0xEA11CC8C, nullptr, 0},  // skivvy
    {0xB118205B, 0x3B8F9DA8, 0xEA11CC8C, nullptr, 0},  // tao
    {0x3AA11345, 0x3B8F9DA8, 0, "Standard", 0},  // nepa
    {0x3AA11345, 0x3B8F9DA8, 0x836059C3, "Off", 0},  // nepa
    {0x3AA11345, 0x3B8F9DA8, 0xEF45CACE, "Orange", 0},  // nepa
    {0x3AA11345, 0x3B8F9DA8, 0xD7409655, nullptr, 0x836059C3},  // nepa
    {0x3AA11345, 0x3B8F9DA8, 0x0F00166C, nullptr, 0},  // nepa
    {0x3AA11345, 0x3B8F9DA8, 0xEA11CC8C, nullptr, 0},  // nepa
    {0x6A4CE228, 0x3B8F9DA8, 0xEF45CACE, "Off", 0},  // seaenchantress
    {0x6A4CE228, 0x3B8F9DA8, 0x0F00166C, "Helm Lights", 0},  // seaenchantress
    {0x6A4CE228, 0x3B8F9DA8, 0x836059C3, nullptr, 0xEF45CACE},  // seaenchantress
    {0x6A4CE228, 0x3B8F9DA8, 0xEA11CC8C, nullptr, 0xEF45CACE},  // seaenchantress
    {0x6A4CE228, 0x3B8F9DA8, 0xD7409655, nullptr, 0xEF45CACE},  // seaenchantress
    {0x6A4CE228, 0x3B8F9DA8, 0x393A2593, nullptr, 0xEF45CACE},  // seaenchantress
    {0x6A4CE228, 0x3B8F9DA8, 0x5C36247A, nullptr, 0xEF45CACE},  // seaenchantress
    {0x6A4CE228, 0x3B8F9DA8, 0x68558998, nullptr, 0xEF45CACE},  // seaenchantress
    {0x6A4CE228, 0x3B8F9DA8, 0x83BBF1DB, nullptr, 0xEF45CACE},  // seaenchantress
    {0x6A4CE228, 0x3B8F9DA8, 0xF3A1D91A, nullptr, 0xEF45CACE},  // seaenchantress
    {0xB1B1F166, 0x04266861, 0, "Standard", 0},  // clarion
    {0x4F16D5EA, 0x04266861, 0, "Standard", 0},  // lurepredator
    {0x24746B27, 0x04266861, 0, "Standard", 0},  // lurepredator
    {0xC7373323, 0x04266861, 0, "Standard", 0},  // shasa
    {0x7352BF49, 0x04266861, 0, "Standard", 0},  // rhode
    {0xB1B1F166, 0x04266861, 0xD114D2AA, "Off", 0},  // clarion
    {0x4F16D5EA, 0x04266861, 0xD114D2AA, "Off", 0},  // lurepredator
    {0x24746B27, 0x04266861, 0xD114D2AA, "Off", 0},  // lurepredator
    {0xC7373323, 0x04266861, 0xD114D2AA, "Off", 0},  // shasa
    {0xB1B1F166, 0x04266861, 0x513FE376, nullptr, 0xD114D2AA},  // clarion
    {0x7352BF49, 0x04266861, 0xD114D2AA, nullptr, 0},  // rhode
    {0x6A4CE228, 0xE3285A0D, 0, "Standard", 0},  // seaenchantress
    {0x6A4CE228, 0xE3285A0D, 0xF03595C7, nullptr, 0},  // seaenchantress
    {0x6A4CE228, 0xE3285A0D, 0xCFFA86D1, nullptr, 0},  // seaenchantress
    {0xB3B0865A, 0xE3285A0D, 0xF03595C7, nullptr, 0},  // dibnah
    {0xB3B0865A, 0xE3285A0D, 0x0F707645, nullptr, 0},  // dibnah
    {0xB3B0865A, 0xE3285A0D, 0xE51FF6AE, nullptr, 0},  // dibnah
    {0x52233AA7, 0xE3285A0D, 0xF03595C7, nullptr, 0},  // torlan
    {0x52233AA7, 0xE3285A0D, 0x0F707645, nullptr, 0},  // torlan
    {0x52233AA7, 0xE3285A0D, 0xE51FF6AE, nullptr, 0},  // torlan
    {0x7352BF49, 0xE3285A0D, 0xF03595C7, nullptr, 0},  // rhode
    {0x7352BF49, 0xE3285A0D, 0x0F707645, nullptr, 0},  // rhode
    {0x7352BF49, 0xE3285A0D, 0xE51FF6AE, nullptr, 0},  // rhode
    {0xC7373323, 0xE3285A0D, 0, "Standard", 0},  // shasa
    {0xC7373323, 0xE3285A0D, 0xF03595C7, "Off", 0},  // shasa
    {0xBECE1B79, 0xE3285A0D, 0, "Standard", 0},  // calder
    {0xBECE1B79, 0xE3285A0D, 0xF03595C7, "Off", 0},  // calder
    {0xBECE1B79, 0xE3285A0D, 0xCFFA86D1, nullptr, 0xF03595C7},  // calder
    {0xBECE1B79, 0xE3285A0D, 0xE51FF6AE, nullptr, 0xF03595C7},  // calder
    {0xBECE1B79, 0xE3285A0D, 0x0F707645, nullptr, 0xF03595C7},  // calder
    {0xC8BF48A5, 0xE3285A0D, 0, "Standard", 0},  // yakuruna
    {0xC8BF48A5, 0xE3285A0D, 0xF03595C7, "Off", 0},  // yakuruna
    {0xC8BF48A5, 0xE3285A0D, 0xCFFA86D1, nullptr, 0xF03595C7},  // yakuruna
    {0xC8BF48A5, 0xE3285A0D, 0xE51FF6AE, nullptr, 0xF03595C7},  // yakuruna
    {0xC8BF48A5, 0xE3285A0D, 0x0F707645, nullptr, 0xF03595C7},  // yakuruna
    {0x5F84AF02, 0xF3B1D1AB, 0, "Standard", 0},  // marquis
    {0x5F84AF02, 0xF3B1D1AB, 0x7B107214, "Off", 0},  // marquis
    {0x52233AA7, 0xF3B1D1AB, 0, "Standard", 0},  // torlan
    {0x52233AA7, 0xF3B1D1AB, 0x7B107214, "Off", 0},  // torlan
    {0x3AA11345, 0xF3B1D1AB, 0, "Standard", 0},  // nepa
    {0x3AA11345, 0xF3B1D1AB, 0x7B107214, "Off", 0},  // nepa
    {0x7352BF49, 0xF3B1D1AB, 0, "Standard", 0},  // rhode
    {0x7352BF49, 0xF3B1D1AB, 0x7B107214, "Off", 0},  // rhode
    {0x7352BF49, 0xF3B1D1AB, 0xC5EA56AD, nullptr, 0},  // rhode
    {0x7352BF49, 0xF3B1D1AB, 0xDC35E3C0, nullptr, 0},  // rhode
    {0xC60ABEAD, 0x960A3BB8, 0, "Standard", 0},  // squalo
    {0xC60ABEAD, 0x960A3BB8, 0xDF28D722, "Off", 0},  // squalo
    {0x7352BF49, 0x960A3BB8, 0, "Standard", 0},  // rhode
    {0x7352BF49, 0x960A3BB8, 0xDF28D722, "Ice Blue", 0},  // rhode
};
constexpr const LightOn* lightOn(uint32_t model, uint32_t slot, uint32_t item) {
    for (const LightOn& l : kLightsOn)
        if (l.model == model && l.slot == slot && l.item == item) return &l;
    return nullptr;
}
// Without the slot: an item goes in one slot only.
constexpr bool lightLeftOut(uint32_t model, uint32_t item) {
    for (const LightOn& l : kLightsOn)
        if (item && l.model == model && l.item == item) return !l.name;
    return false;
}
// The choice that is dark: it stands first of the items.
constexpr uint32_t kUnderglowOff = 0xF96D29E9;
constexpr bool lightOff(uint32_t model, uint32_t item) {
    if (item == kUnderglowOff) return true;
    for (const LightOn& l : kLightsOn)
        if (item && l.model == model && l.item == item) return l.name && l.name[0] == 'O' && l.name[1] == 'f';
    return false;
}
