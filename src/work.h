// What was bought for the boats, as it is kept: in the player's save (packed, through VISE) and in ViceGarageBoats-upgrades.txt beside the plugin, which was the
// only place up to 0.2.0. No calls of the game or of Windows here: tests/work_test.cpp.
//
// The save decides. The file is still written: 0.2.0 reads it, and a save without anything of ours in it gets its boats' work from there. Only when an older version
// (or a VISE that keeps no data in saves) wrote the file after the save got its data does the file know better: the time of that is kept in the file ("legacy").
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "upgrades.h"

namespace work {

constexpr int kMost = 400;  // as many as the game keeps vehicles
struct Entry { uint32_t look; upgrades::Boat b; };
struct List {
    Entry all[kMost];
    int count = 0;
    const upgrades::Boat* find(uint32_t look) const {
        for (int i = 0; i < count; i++)
            if (all[i].look == look) return &all[i].b;
        return nullptr;
    }
    bool put(uint32_t look, const upgrades::Boat& b) {  // false: no room
        for (int i = 0; i < count; i++)
            if (all[i].look == look) return all[i].b = b, true;
        if (count == kMost) return false;
        all[count++] = {look, b};
        return true;
    }
    void drop(uint32_t look) {
        for (int i = 0; i < count; i++)
            if (all[i].look == look) return void(all[i] = all[--count]);
    }
};

constexpr uint32_t seconds(uint64_t windows) { return static_cast<uint32_t>(windows / 10000000 - 11644473600ull); }  // of Windows' time, since 1970

// ---- the file ----
struct File {
    List boats;
    uint32_t legacy = 0;  // saves that got their data before this (seconds since 1970) take their boats' work from the file
    std::string others;   // lines that are not understood stay as they are
};
constexpr char kLegacy[] = "; saves older than %u take their boats from here";
// written: when the file was changed, for one that an older version wrote.
inline void read(const std::string& text, uint32_t written, File& f) {
    f.boats.count = 0, f.legacy = written, f.others.clear();
    for (size_t from = 0; from < text.size();) {
        size_t to = text.find('\n', from);
        if (to == std::string::npos) to = text.size();
        const std::string line = text.substr(from, to - from);
        from = to + 1;
        uint32_t look = 0;
        unsigned int t = 0;
        upgrades::Boat b;
        if (sscanf_s(line.c_str(), kLegacy, &t) == 1) f.legacy = t;
        else if (line.empty() || line[0] == ';' || line[0] == '\r') continue;
        else if (upgrades::parse(line.c_str(), look, b)) f.boats.put(look, b);
        else f.others += line + '\n';
    }
}
inline std::string write(const File& f) {
    std::string text = "; ViceGarageBoats: what each registered boat got at Rub 'n' Tug (its look = engine propeller turbo, then slot:item). It is in the save too.\n";
    char b[upgrades::kLine];
    text.append(b, snprintf(b, sizeof(b), kLegacy, f.legacy)) += '\n';
    for (int i = 0; i < f.boats.count; i++)
        if (f.boats.all[i].b.any()) text.append(b, upgrades::format(b, sizeof(b), f.boats.all[i].look, f.boats.all[i].b));
    return text + f.others;
}

// ---- in the save ----
// "VGB1", the length, a check sum of all after it, when it was last changed, how many boats and slots; the slots; then for each boat its look, its levels, how many
// mods, and for each the number of its slot and the item. VISE keeps 4096 bytes under a name, so it lies in pieces under several.
constexpr int kPieces = 3;
constexpr size_t kPiece = 4096, kRoom = kPieces * kPiece, kHead = 20;
constexpr char kMagic[4] = {'V', 'G', 'B', '1'};
inline uint32_t sum(const char* p, size_t n) {
    uint32_t h = 2166136261u;
    while (n--) h = (h ^ static_cast<uint8_t>(*p++)) * 16777619u;
    return h;
}
namespace detail {
template <typename T> void put(char* to, size_t& at, T v) { memcpy(to + at, &v, sizeof(v)), at += sizeof(v); }
template <typename T> bool get(const char* from, size_t size, size_t& at, T& v) { return at + sizeof(v) <= size && (memcpy(&v, from + at, sizeof(v)), at += sizeof(v), true); }
}  // namespace detail
// The bytes used. fitted: how many of the boats are in it.
inline size_t pack(const List& l, uint32_t when, char (&to)[kRoom], int& fitted) {
    uint32_t slot[255];
    int slots = 0;
    const auto number = [&](uint32_t s) {
        int k = 0;
        while (k < slots && slot[k] != s) k++;
        return k;
    };
    size_t body = 0;
    for (fitted = 0; fitted < l.count; fitted++) {
        const upgrades::Boat& b = l.all[fitted].b;
        const int before = slots;
        bool room = true;
        for (int i = 0; i < b.mods && room; i++)
            if (number(b.mod[i].slot) == slots && (room = slots < 255)) slot[slots++] = b.mod[i].slot;
        const size_t mine = 7 + 5u * b.mods;
        if (!room || kHead + 4u * slots + body + mine > kRoom) {
            slots = before;
            break;
        }
        body += mine;
    }
    size_t at = 12;
    detail::put(to, at, when), detail::put(to, at, static_cast<uint16_t>(fitted)), detail::put(to, at, static_cast<uint16_t>(slots));
    for (int i = 0; i < slots; i++) detail::put(to, at, slot[i]);
    for (int k = 0; k < fitted; k++) {
        const upgrades::Boat& b = l.all[k].b;
        detail::put(to, at, l.all[k].look), detail::put(to, at, static_cast<uint16_t>(b.up.at[0] | b.up.at[1] << 4 | b.up.at[2] << 8)), detail::put(to, at, static_cast<uint8_t>(b.mods));
        for (int i = 0; i < b.mods; i++) detail::put(to, at, static_cast<uint8_t>(number(b.mod[i].slot))), detail::put(to, at, b.mod[i].item);
    }
    size_t head = 0;
    memcpy(to, kMagic, 4), head = 4;
    detail::put(to, head, static_cast<uint32_t>(at)), detail::put(to, head, sum(to + 12, at - 12));
    return at;
}
enum class Got { nothing, good, broken, newer };
inline Got unpack(const char* from, size_t size, List& l, uint32_t& when) {
    l.count = 0, when = 0;
    if (!size) return Got::nothing;
    if (size < kHead || memcmp(from, kMagic, 3)) return Got::broken;
    if (from[3] != kMagic[3]) return Got::newer;
    size_t at = 4;
    uint32_t length = 0, check = 0, w = 0;
    uint16_t boats = 0, slots = 0;
    detail::get(from, size, at, length), detail::get(from, size, at, check);
    if (length < kHead || length > size || sum(from + 12, length - 12) != check) return Got::broken;
    size = length;
    detail::get(from, size, at, w), detail::get(from, size, at, boats), detail::get(from, size, at, slots);
    uint32_t slot[255];
    bool ok = boats <= kMost && slots <= 255;
    for (int i = 0; ok && i < slots; i++) ok = detail::get(from, size, at, slot[i]);
    for (int k = 0; ok && k < boats; k++) {
        Entry& e = l.all[k];
        uint16_t levels = 0;
        uint8_t mods = 0;
        e.b = {};
        ok = detail::get(from, size, at, e.look) && detail::get(from, size, at, levels) && detail::get(from, size, at, mods) && mods <= upgrades::kItems;
        for (int i = 0; ok && i < upgrades::kKinds; i++) e.b.up.at[i] = levels >> 4 * i & 15, ok = e.b.up.at[i] < upgrades::kAll[i].levels;
        for (int i = 0; ok && i < mods; i++) {
            uint8_t s = 0;
            ok = detail::get(from, size, at, s) && s < slots && detail::get(from, size, at, e.b.mod[i].item);
            if (ok) e.b.mod[i].slot = slot[s];
        }
        e.b.mods = mods;
        if (ok) l.count = k + 1;
    }
    if (!ok) return l.count = 0, Got::broken;
    return when = w, Got::good;
}

// ---- both ----
// A save was read, with its data of that time (0: it has none). True: the file knew better about some of its boats.
inline bool meet(List& save, uint32_t& when, const File& f) {
    if (when >= f.legacy) return false;
    bool changed = false;
    for (int i = 0; i < save.count; i++)
        if (const upgrades::Boat* b = f.boats.find(save.all[i].look)) save.all[i].b = *b, changed = true;
    when = f.legacy;  // a boat the file does not name keeps what it has: it may be the file of a new folder
    return changed;
}
// That boat is registered in this save. True: it was not in the save's data yet and is now, with what the file has for it or as one without any work: so the
// save remembers that too, when the boat gets work done later and an older save is loaded again.
inline bool adopt(List& save, uint32_t look, const File& f) {
    if (!look || save.find(look)) return false;
    const upgrades::Boat* b = f.boats.find(look);
    return save.put(look, b ? *b : upgrades::Boat{});
}
// What the save has and the file does not, as in a new game folder: into the file, for older versions. True: something was.
inline bool copyMissing(const List& save, File& f) {
    bool any = false;
    for (int i = 0; i < save.count; i++)
        if (save.all[i].b.any() && !f.boats.find(save.all[i].look)) any |= f.boats.put(save.all[i].look, save.all[i].b);
    return any;
}

}  // namespace work
