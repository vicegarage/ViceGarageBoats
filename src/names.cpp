#include "names.h"

#include <atomic>
#include <cstdio>
#include <cstring>

#include "host.h"
#include "marinas.h"
#include "over.h"
#include "rows.h"
#include "where.h"

namespace names {
namespace {

using namespace rows;

constexpr uint32_t kGameGarage = 0x0F5C8469;  // one the realty app sells. Its name is a plain text, as ours are

struct Text { void* const* functions; const char* words; };
using Find = Text* (*)(uint32_t tables, void* list, uint32_t key);
Find o_find;
Text* g_ours;  // one for each marina. Never freed, as the game may keep a text
std::atomic<void* const*> g_plain{nullptr};  // the functions of a plain text, from the game's own garage

Text* hkFind(uint32_t tables, void* list, uint32_t key) {
    Text* t = o_find(tables, list, key);
    int marina = t ? -1 : marinas::byPlace(key);
    if (marina < 0 && !t)
        if (const int b = marinas::byBerthsKey(key); b >= 0) marina = marinas::kCount + b;  // the line with the berths
    if (marina < 0) return t;
    void* const* plain = g_plain;
    if (!plain)
        if (const Text* like = o_find(tables, list, kGameGarage)) g_plain = plain = like->functions;
    if (!plain) return nullptr;
    g_ours[marina].functions = plain;
    return &g_ours[marina];
}

}  // namespace

const char* add() {
    uint8_t* m = memory(0x1000);
    if (!m) return "no memory";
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
    return over::hook(where::rva(where::kFindText), &hkFind, &o_find);
}

}  // namespace names
