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
#include "words.h"

namespace names {
namespace {

using namespace rows;

// The game has two kinds of text: plain words, and a list of forms to choose from (one or many, him or her). Ours are plain. Which kind a text of the
// game's is depends on the language: Mitchel Auto Center is plain in English and a list in French. So never take the functions of one of its
// texts for ours without knowing it is plain: read as a list, ours stop the game.
struct Text { void* const* functions; const char* words; };
std::atomic<void* const*> g_plain{nullptr};  // the functions of a plain text, from the first one of the game's that comes by
// A plain text is known by its second function, which gives the words: a checksum of all its code. It has no addresses in it.
constexpr size_t kGiveWords = 33;
constexpr uint64_t kGiveWordsSum = 0x51E35394F366C3D8ull;
bool isPlain(const Text* t) {
    void* functions[2];
    uint8_t code[kGiveWords];
    if (!copy(functions, t->functions, sizeof(functions)) || !copy(code, functions[1], sizeof(code))) return false;
    uint64_t h = 0xCBF29CE484222325ull;
    for (const uint8_t b : code) h = (h ^ b) * 0x100000001B3ull;
    return h == kGiveWordsSum;
}
using Find = Text* (*)(uint32_t tables, void* list, uint32_t key);
Find o_find;
// The texts in add()'s memory: the marinas' names, the boat shops' names, what the map says about the shops.
constexpr int kShopText = marinas::kCount, kAboutText = kShopText + shops::kCount, kGroupText = kAboutText + 1;
constexpr int kShopWords = 0xA00, kGroupWords = 0xB80, kAboutWords = 0xC00;  // where in it: the shops' names 64 bytes each, then their group's
static_assert((kGroupText + 1) * sizeof(Text) <= 0x400 && kShopWords + shops::kCount * 64 <= kGroupWords && kGroupWords + sizeof(shops::kGroupName) <= kAboutWords &&
                  sizeof(shops::kAbout) <= 0x400, "the texts overlap in add()'s memory");
// The game's words about a garage on the map, and ours for a marina. Ours have ids of their own, from kBerthWord on: the map makes a card's
// texts from their ids, so the one it asks for is changed there.
constexpr uint32_t kBerthWord = 0x7647B590;
struct Berth { uint32_t key; char words[96]; };
constexpr Berth kBerthWords[] = {{0x75F513FA, EN("Secure ~b~berths~b~ for your boats. Boats moored here will be safe until you take them out.")},
                                 {0xC9AF6B1C, EN("Berths")},              // Parking Spots
                                 {0x28289E3D, EN("+1 Empty Berth")},      // +1 Empty Parking Spot
                                 {0x6626C03C, EN("+~1~ Empty Berths")},   // the same for more
                                 {0x45F38A6E, EN("Berths Full")},         // Parking Full
                                 {0x7647B595, "Boat Hoes"}};          // no words of the game's: who sends the notice about a bought marina
constexpr int kBerthTexts = sizeof(kBerthWords) / sizeof(kBerthWords[0]);
constexpr uint32_t kBoatHoes = kBerthWord + kBerthTexts - 1;
static_assert(kBerthWords[kBerthTexts - 1].key == kBoatHoes, "our own words come last, under their own id");
Text* g_berths;  // in memory of its own, never freed either
char* g_spare;  // two rooms for each text below in the game's language: the one not in use is written, then it takes over
constexpr size_t kRoom = 0x400;
Text* g_ours;  // one for each marina. Never freed, as the game may keep a text

Text* hkFind(uint32_t tables, void* list, uint32_t key) {
    Text* t = o_find(tables, list, key);
    void* const* plain = g_plain.load(std::memory_order_relaxed);
    if (!plain) {
        if (!t || !isPlain(t)) return t;
        g_plain = plain = t->functions;
    }
    const auto ours = [plain](Text& text) {
        text.functions = plain;
        return &text;
    };
    if (t && shops::byPlace(icons::focus()) >= 0)  // a Pay 'n' Spray's words about itself while the map shows one of the boat shops: ours
        for (const uint32_t say : shops::kSprayAbout)
            if (key == say) return ours(g_ours[kAboutText]);
    if (const uint32_t i = key - kBerthWord; !t && i < static_cast<uint32_t>(kBerthTexts))
        return ours(g_berths[i]);
    int marina = t ? -1 : marinas::byPlace(key);
    if (marina < 0 && !t)
        if (const int s = shops::byPlace(key); s >= 0) marina = kShopText + s;                // a boat shop's name
        else if (key == shops::kAboutKey) marina = kAboutText;                                // what the map says about them
        else if (key == shops::kGroup) marina = kGroupText;                                   // their group's name on the map: its id
    return marina < 0 ? t : ours(g_ours[marina]);
}

// The realty app says "0 Parking Spots" of a marina: what it has are berths (the user, 2026-12-22). The app keeps a record of each property, and
// tells its screen when its list has changed. Each record holds that line as a text of its own, which the game has made from its words and the number,
// in a buffer of 4 KB that no other record uses. So a marina's gets our words before the screen hears of it.
// A text without a number is the game's own words, used all over ("1 Parking Spot"): never written to.
struct Made { void* const* functions; uint32_t users; char* words; uint32_t* numbers; uint64_t tables; uint64_t key; };  // a text of the game's
struct Holder { void* functions[3]; Made* text; };  // what a script's field points to
constexpr uint32_t kSpots = 0x90E8B98A;  // "~1~ Parking Spots"
constexpr uint32_t kPlace = 0x18, kLine = 0x28, kMostRecords = 64;  // in a record
static_assert(sizeof(Made) == 0x30 && sizeof(Holder) == 0x20);
void (*o_listTold)(uint8_t** list);

template <class T> bool get(T& to, const void* from) { return reinterpret_cast<uintptr_t>(from) > 0xFFFF && rows::copy(&to, from, sizeof(T)); }
void sayBerths(uint8_t** field) {
    uint8_t *list = nullptr, *all = nullptr, *entry = nullptr, *record = nullptr;
    uint32_t n = 0, place = 0;
    if (!get(list, field) || !get(all, list + 8) || !get(n, list + 0x10) || n > kMostRecords) return;
    for (uint32_t i = 0; i < n; i++) {
        if (!get(entry, all + 0x28 + 8 * i) || !get(record, entry + 8) || !get(place, record + kPlace)) return;  // some other app's list
        const int marina = marinas::byPlace(place);
        uint8_t* line = nullptr;
        Holder holder;
        Made text;
        uint32_t number = 1;
        if (marina < 0 || !get(line, record + kLine) || !get(holder, line) || !get(text, holder.text)) continue;
        if (text.key != kSpots || text.users != 1 || !get(number, reinterpret_cast<uint8_t*>(text.numbers) + 8) || number) continue;
        char words[200] = {};
        marinas::berthsText(marinas::kAll[marina], words, sizeof(words), words::get);
        if (reinterpret_cast<uintptr_t>(text.words) > 0xFFFF) rows::copy(text.words, words, strlen(words) + 1);
    }
}
void hkListTold(uint8_t** list) {
    sayBerths(list);
    o_listTold(list);
}

// The car delivery app tells how many parking spots a bought property adds, when the phone is put away: "+0 Parking spots" for a marina. It says the berths.
// That text, too, is made from its words and the number, in a buffer of its own.
constexpr uint32_t kAdded = 0x93170F9C;  // "+~1~ Parking spots"
std::atomic<int> g_got{-1};
std::atomic<uint8_t*> g_notice{nullptr};  // the text of a marina's notice, from when it is made until the screen hears of the notice
std::atomic<uint64_t> g_appPicture{0};
using MakeText = void* (*)(uint8_t** field, uint32_t, uint32_t key, void* numbers, void* more);
MakeText o_makeText;
void* hkMakeText(uint8_t** field, uint32_t a, uint32_t key, void* numbers, void* more) {
    for (int i = 0; i < kBerthTexts; i++)  // a marina's card on the map
        if (key == kBerthWords[i].key && marinas::byPlace(icons::card()) >= 0) key = kBerthWord + i;
    void* r = o_makeText(field, a, key, numbers, more);
    const int marina = key == kAdded ? g_got.load() : -1;
    uint8_t* line = nullptr;
    Holder holder;
    Made text;
    uint32_t number = 1;
    if (marina < 0 || !get(line, field) || !get(holder, line) || !get(text, holder.text)) return r;
    if (text.key != kAdded || text.users != 1 || !get(number, reinterpret_cast<uint8_t*>(text.numbers) + 8) || number) return r;
    char words[200] = "+";
    marinas::berthsText(marinas::kAll[marina], words + 1, sizeof(words) - 1, words::get);
    if (reinterpret_cast<uintptr_t>(text.words) > 0xFFFF) rows::copy(text.words, words, strlen(words) + 1), g_notice = line;
    return r;
}

// That notice comes from the car delivery app. A marina's is to come from ours (the user, 2026-12-28): its sender's name and picture are changed before the
// screen hears that the notice was added to its list. The game puts it together and adds it right after it has made the text.
constexpr uint32_t kSender = 0x14, kLines = 0x28, kPicture = 0x38;  // in a notice: the id of the sender's name, the list of its lines, the picture's name
constexpr uint32_t kLineText = 0x18;                                // in a line
constexpr uint32_t kCarDelivery = 0x90E1654F;
// Asked for by the script's own call "added to a list", not by the function behind it: that one belongs to the rows of the delivery app, and ViceGaragePics turns itself
// off when another mod has it first (2026-12-28).
struct Call { uint8_t** given; };  // what the script gave: the list's field, then the place in it
using AddedAt = void (*)(Call* call);
AddedAt o_addedAt;
uint8_t* itemOf(const void* field, int at) {  // of the list a field points to
    uint8_t *list = nullptr, *all = nullptr, *entry = nullptr, *item = nullptr;
    uint32_t room = 0;
    if (at < 0 || !get(list, field) || !get(all, list + 8) || !get(room, all + 0xC) || static_cast<uint32_t>(at) >= room || room > kMostRecords) return nullptr;
    return get(entry, all + 0x28 + 8 * at) && get(item, entry + 8) ? item : nullptr;
}
void hkAddedAt(Call* call) {
    if (uint8_t* const text = g_notice.load()) {
        uint32_t sender = 0;
        uint8_t* said = nullptr;
        uint8_t** given = nullptr;
        uint8_t* list = nullptr;
        int at = -1;
        const bool heard = get(given, call) && get(list, given) && get(at, given + 1);
        uint8_t* const notice = heard ? itemOf(list, at) : nullptr;
        const uint64_t picture = g_appPicture;
        if (notice && get(sender, notice + kSender) && sender == kCarDelivery)
            if (uint8_t* const line = itemOf(notice + kLines, 0); line && get(said, line + kLineText) && said == text) {
                g_notice = nullptr;
                if (picture) rows::copy(notice + kSender, &kBoatHoes, sizeof(kBoatHoes)), rows::copy(notice + kPicture, &picture, sizeof(picture));
            }
    }
    o_addedAt(call);
}

}  // namespace

void got(int marina) { g_got = marina; }
void appPicture(uint64_t name) { g_appPicture = name; }

// The map's words in the game's language: when it has changed.
void speak() {
    if (!g_spare) return;
    static int turn[kBerthTexts + 1];
    for (int i = 0; i <= kBerthTexts; i++) {
        Text& t = i < kBerthTexts ? g_berths[i] : g_ours[kAboutText];
        char now[kRoom];
        words::fill(now, words::get(i < kBerthTexts ? kBerthWords[i].words : shops::kAbout));
        if (!strcmp(now, t.words)) continue;
        char* to = g_spare + (i * 2 + (turn[i] ^= 1)) * kRoom;
        strcpy_s(to, kRoom, now);
        t.words = to;
    }
}

const char* add() {
    uint8_t* m = memory(0x1000);
    uint8_t* b = memory(sizeof(kBerthWords) + kBerthTexts * sizeof(Text));
    if (!m || !b) return "no memory";
    g_spare = reinterpret_cast<char*>(memory(kRoom * 2 * (kBerthTexts + 1)));
    g_berths = reinterpret_cast<Text*>(b);
    memcpy(b + kBerthTexts * sizeof(Text), kBerthWords, sizeof(kBerthWords));
    for (int i = 0; i < kBerthTexts; i++) g_berths[i].words = reinterpret_cast<const Berth*>(b + kBerthTexts * sizeof(Text))[i].words;
    g_ours = reinterpret_cast<Text*>(m);
    for (int i = 0; i < marinas::kCount; i++) {
        char* words = reinterpret_cast<char*>(m + 0x400 + i * 64);
        strcpy_s(words, 64, marinas::kAll[i].name);
        g_ours[i].words = words;
    }
    for (int i = 0; i < shops::kCount; i++) {
        char* words = reinterpret_cast<char*>(m + kShopWords + i * 64);
        strcpy_s(words, 64, shops::kMapNames[i]);
        g_ours[kShopText + i].words = words;
    }
    char* about = reinterpret_cast<char*>(m + kAboutWords);
    strcpy_s(about, 0x400, shops::kAbout);
    g_ours[kAboutText].words = about;
    char* group = reinterpret_cast<char*>(m + kGroupWords);
    strcpy_s(group, kAboutWords - kGroupWords, shops::kGroupName);
    g_ours[kGroupText].words = group;
    speak();
    if (const char* why = over::hook(where::rva(where::kListTold), &hkListTold, &o_listTold)) game::logf("the realty app says parking spots of the marinas: %s", why);
    if (const char* why = over::hook(where::rva(where::kFindText), &hkFind, &o_find)) return why;
    if (const char* why = over::hook(where::rva(where::kMakeText), &hkMakeText, &o_makeText)) game::logf("the map and the car delivery app say parking spots of the marinas: %s", why);
    if (const char* why = over::hook(where::rva(where::kAddedAt), &hkAddedAt, &o_addedAt)) game::logf("the notice about a bought marina comes from the car delivery app: %s", why);
    return nullptr;
}

}  // namespace names
