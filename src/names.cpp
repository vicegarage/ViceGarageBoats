#include "names.h"

#include <atomic>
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
    const int marina = t ? -1 : marinas::byPlace(key);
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
    }
    return over::hook(where::rva(where::kFindText), &hkFind, &o_find);
}

}  // namespace names
