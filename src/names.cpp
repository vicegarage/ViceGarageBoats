#include "names.h"

#include <atomic>
#include <cstdio>
#include <cstring>

#include "game.h"
#include "host.h"
#include "icons.h"
#include "marinas.h"
#include "over.h"
#include "rows.h"
#include "shops.h"
#include "where.h"

namespace names {
namespace {

using namespace rows;

constexpr uint32_t kGameGarage = 0x0F5C8469;  // one the realty app sells. Its name is a plain text, as ours are

struct Text { void* const* functions; const char* words; };
using Find = Text* (*)(uint32_t tables, void* list, uint32_t key);
Find o_find;
// The texts in add()'s memory: the marinas' names, their lines with the berths, the boat shops' names, what the map says about the shops.
constexpr int kShopText = 2 * marinas::kCount, kAboutText = kShopText + shops::kCount, kGroupText = kAboutText + 1;
static_assert((kGroupText + 1) * sizeof(Text) <= 0x400 && 0xB00 + sizeof(shops::kGroupName) <= 0xC00 && 0x800 + marinas::kCount * 96 <= 0xA00 && 0xA00 + shops::kCount * 64 <= 0xC00 &&
                  sizeof(shops::kAbout) <= 0x400, "the texts overlap in add()'s memory");
// The game's words about a garage on the map, and ours for a marina. Ours have ids of their own, from kBerthWord on: the map makes a card's
// texts from their ids, so the one it asks for is changed there.
constexpr uint32_t kBerthWord = 0x7647B590;
struct Berth { uint32_t key; char words[96]; };
constexpr Berth kBerthWords[] = {{0x75F513FA, "Secure ~b~berths~b~ for your boats. Boats moored here will be safe until you take them out."},
                                 {0xC9AF6B1C, "Berths"},              // Parking Spots
                                 {0x28289E3D, "+1 Empty Berth"},      // +1 Empty Parking Spot
                                 {0x6626C03C, "+~1~ Empty Berths"},   // the same for more
                                 {0x45F38A6E, "Berths Full"}};        // Parking Full
constexpr int kBerthTexts = sizeof(kBerthWords) / sizeof(kBerthWords[0]);
Text* g_berths;  // in memory of its own, never freed either
Text* g_ours;  // one for each marina. Never freed, as the game may keep a text
std::atomic<void* const*> g_plain{nullptr};  // the functions of a plain text, from the game's own garage

Text* hkFind(uint32_t tables, void* list, uint32_t key) {
    Text* t = o_find(tables, list, key);
    if (t && shops::byPlace(icons::focus()) >= 0)  // a Pay 'n' Spray's words about itself while the map shows one of the boat shops: ours
        for (const uint32_t say : shops::kSprayAbout)
            if (key == say) {
                g_ours[kAboutText].functions = t->functions;
                return &g_ours[kAboutText];
            }
    if (const uint32_t i = key - kBerthWord; !t && i < static_cast<uint32_t>(kBerthTexts))
        if (const Text* like = o_find(tables, list, kBerthWords[i].key)) {
            g_berths[i].functions = like->functions;
            return &g_berths[i];
        }
    int marina = t ? -1 : marinas::byPlace(key);
    if (marina < 0 && !t)
        if (const int b = marinas::byBerthsKey(key); b >= 0) marina = marinas::kCount + b;  // the line with the berths
        else if (const int s = shops::byPlace(key); s >= 0) marina = kShopText + s;          // a boat shop's name
        else if (key == shops::kAboutKey) marina = kAboutText;                                // what the map says about them
        else if (key == shops::kGroup) marina = kGroupText;                                   // their group's name on the map: its id
    if (marina < 0) return t;
    void* const* plain = g_plain;
    if (!plain)
        if (const Text* like = o_find(tables, list, kGameGarage)) g_plain = plain = like->functions;
    if (!plain) return nullptr;
    g_ours[marina].functions = plain;
    return &g_ours[marina];
}

using MakeText = void* (*)(uint8_t** field, uint32_t, uint32_t key, void* numbers, void* more);
MakeText o_makeText;
void* hkMakeText(uint8_t** field, uint32_t a, uint32_t key, void* numbers, void* more) {
    for (int i = 0; i < kBerthTexts; i++)
        if (key == kBerthWords[i].key && marinas::byPlace(icons::card()) >= 0) key = kBerthWord + i;
    return o_makeText(field, a, key, numbers, more);
}

}  // namespace

const char* add() {
    uint8_t* m = memory(0x1000);
    uint8_t* b = memory(sizeof(kBerthWords) + kBerthTexts * sizeof(Text));
    if (!m || !b) return "no memory";
    g_berths = reinterpret_cast<Text*>(b);
    memcpy(b + kBerthTexts * sizeof(Text), kBerthWords, sizeof(kBerthWords));
    for (int i = 0; i < kBerthTexts; i++) g_berths[i].words = reinterpret_cast<const Berth*>(b + kBerthTexts * sizeof(Text))[i].words;
    g_ours = reinterpret_cast<Text*>(m);
    for (int i = 0; i < marinas::kCount; i++) {
        char* words = reinterpret_cast<char*>(m + 0x400 + i * 64);
        strcpy_s(words, 64, marinas::kAll[i].name);
        g_ours[i].words = words;
        char* line = reinterpret_cast<char*>(m + 0x800 + i * 96);  // "Bayside - 4 small and 1 medium berth"
        const char* const sizeName[] = {"small", "medium", "big"};
        int kinds = 0, said = 0, last = 0;
        for (int z = 0; z < 3; z++) kinds += marinas::countOf(marinas::kAll[i], static_cast<sizes::Size>(z)) > 0;
        int n = snprintf(line, 96, "%s - ", marinas::kRegionWords[i]);
        for (int z = 0; z < 3; z++)
            if (const int c = marinas::countOf(marinas::kAll[i], static_cast<sizes::Size>(z)))
                n += snprintf(line + n, 96 - n, "%s%d %s", !said ? "" : said + 1 == kinds ? " and " : ", ", c, sizeName[z]), said++, last = c;
        snprintf(line + n, 96 - n, last == 1 ? " berth" : " berths");
        g_ours[marinas::kCount + i].words = line;
    }
    for (int i = 0; i < shops::kCount; i++) {
        char* words = reinterpret_cast<char*>(m + 0xA00 + i * 64);
        strcpy_s(words, 64, shops::kMapNames[i]);
        g_ours[kShopText + i].words = words;
    }
    char* about = reinterpret_cast<char*>(m + 0xC00);
    strcpy_s(about, 0x400, shops::kAbout);
    g_ours[kAboutText].words = about;
    char* group = reinterpret_cast<char*>(m + 0xB00);
    strcpy_s(group, 0x100, shops::kGroupName);
    g_ours[kGroupText].words = group;
    if (const char* why = over::hook(where::rva(where::kFindText), &hkFind, &o_find)) return why;
    if (const char* why = over::hook(where::rva(where::kMakeText), &hkMakeText, &o_makeText)) game::logf("the map says parking spots of the marinas: %s", why);
    return nullptr;
}

}  // namespace names
