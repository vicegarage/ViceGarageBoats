// Our group's filter on the map, made from the Pay 'n' Sprays' (icons.cpp says what a record is). The map's screen keeps the address of the record it draws from, so a
// copy is never freed, and nothing in it points into the game's own lists: those can go while the copy stays (B-012). No calls of the game here: tests/filter_test.cpp.
#pragma once
#include <cstdint>
#include <cstring>

namespace filter {

constexpr uint32_t kSprayPicture = 0x40523E2E, kAnchor = 0xB3C891A9;  // blip_store_paynspray, blip_store_mod_boat
constexpr uint32_t kModShopKind = 0xCE2897C4;
constexpr uint32_t kRecord = 0x28, kMaxItems = 8, kMaxPictures = 64;
// A record with all it leads to, by value.
struct Content {
    uint8_t record[kRecord], items[kMaxItems][kRecord];
    uint32_t picture[kMaxItems][kMaxPictures];
};
struct Filter {
    const uint8_t* from;
    Content was;  // the game's, as it was when `mine` was made
    Content mine;
};
constexpr int kFilters = 4;  // the map has three lists, and one of them has the groups

template <class T> T at(const uint8_t* p, int offset) {
    T v;
    memcpy(&v, p + offset, sizeof(v));
    return v;
}
// copy(to, from, bytes): false when that can't be read. False: not a record as expected.
template <class Copy> bool read(const uint8_t* from, Content& c, Copy copy) {
    memset(&c, 0, sizeof(c));
    if (!copy(c.record, from, kRecord)) return false;
    const uint8_t* const items = at<const uint8_t*>(c.record, 0x18);
    const uint16_t n = at<uint16_t>(c.record, 0x20);
    if (!items || !n || n > kMaxItems || !copy(c.items, items, n * kRecord)) return false;
    for (int i = 0; i < n; i++) {
        const uint8_t* const pictures = at<const uint8_t*>(c.items[i], 8);
        const uint16_t k = at<uint16_t>(c.items[i], 0x10);
        if (k > kMaxPictures || (k && (!pictures || !copy(c.picture[i], pictures, k * 4)))) return false;
    }
    return true;
}
// `mine` from `was`: the item with the Pay 'n' Sprays' picture becomes the mod shops' kind with the anchor only, and all it leads to is its own.
inline bool make(Filter& f, uint32_t id) {
    const uint16_t n = at<uint16_t>(f.was.record, 0x20);
    int ours = -1;
    for (int i = 0; i < n && ours < 0; i++)
        if (at<uint16_t>(f.was.items[i], 0x10) == 1 && f.was.picture[i][0] == kSprayPicture) ours = i;
    if (ours < 0) return false;
    Content c = f.was;
    memcpy(c.record, &id, 4);
    memcpy(c.items[ours], &kModShopKind, 4), memcpy(c.items[ours] + 4, &kModShopKind, 4);
    c.picture[ours][0] = kAnchor;
    const uint8_t* const items = f.mine.items[0];
    memcpy(c.record + 0x18, &items, 8);
    for (int i = 0; i < n; i++) {
        const uint16_t k = at<uint16_t>(c.items[i], 0x10);
        const uint32_t* const pictures = k ? f.mine.picture[i] : nullptr;
        memcpy(c.items[i] + 8, &pictures, 8), memcpy(c.items[i] + 0x12, &k, 2);
    }
    f.mine = c;
    return true;
}
// Our record for the game's at `from`; null when that one is not as expected (then the category's is drawn).
template <class Copy> uint8_t* of(Filter (&all)[kFilters], const uint8_t* from, uint32_t id, Copy copy) {
    static Content now;
    if (!read(from, now, copy)) return nullptr;
    Filter* f = nullptr;
    for (Filter& a : all)
        if (a.from == from) f = &a;
    if (f && !memcmp(&f->was, &now, sizeof(now))) return f->mine.record;
    for (int i = 0; i < kFilters && !f; i++)
        if (!all[i].from) f = &all[i];
    if (!f) return nullptr;
    f->was = now;
    if (!make(*f, id)) return f->from = nullptr, nullptr;
    f->from = from;
    return f->mine.record;
}

}  // namespace filter
