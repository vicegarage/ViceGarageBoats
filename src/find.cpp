#include "find.h"

#include <cstring>

namespace find {
namespace {

template <class T> T at(const uint8_t* p) {
    T v;
    memcpy(&v, p, sizeof(v));
    return v;
}

struct Image { const uint8_t* at; uint32_t size, code, codeEnd, list, listSize, dataEnd; };

bool read(const uint8_t* p, Image& i) {
    if (!p || at<uint16_t>(p) != 0x5A4D) return false;
    const uint8_t* h = p + at<uint32_t>(p + 0x3C);
    if (at<uint32_t>(h) != 0x4550 || at<uint16_t>(h + 24) != 0x20B) return false;
    i.at = p, i.size = at<uint32_t>(h + 24 + 56), i.list = at<uint32_t>(h + 24 + 112 + 3 * 8), i.listSize = at<uint32_t>(h + 24 + 112 + 3 * 8 + 4);
    const uint8_t* s = h + 24 + at<uint16_t>(h + 20);
    for (int n = at<uint16_t>(h + 6); n > 0; n--, s += 40)
        if (at<uint32_t>(s + 36) & 0x20000000) {  // the first with code in it
            i.code = at<uint32_t>(s + 12), i.codeEnd = i.code + at<uint32_t>(s + 8);
            return i.list && i.codeEnd <= i.size && i.list < i.size && i.listSize <= i.size - i.list;
        }
    return false;
}

uint64_t sumOf(const Image& i, uint32_t f, uint32_t size) {
    const uint8_t* b = i.at + f;
    uint64_t h = 0xCBF29CE484222325ull;
    const auto add = [&](uint8_t v) { h = (h ^ v) * 0x100000001B3ull; };
    for (uint32_t k = kSkip; k < size;) {
        add(b[k]);
        if (k + 5 <= size) {
            const int64_t to = int64_t(f) + k + 5 + at<int32_t>(b + k + 1);
            const bool jump = (b[k] == 0xE8 || b[k] == 0xE9) && to >= i.code && to < i.codeEnd && !(to >= f && to < int64_t(f) + size);
            const bool data = (b[k] & 0xC7) == 5 && to >= i.codeEnd && to < i.dataEnd;
            if (jump || data) {
                for (int z = 0; z < 4; z++) add(0);
                k += 5;
                continue;
            }
        }
        k++;
    }
    return h;
}

}  // namespace

bool all(const uint8_t* image, const Print* prints, int printCount, const From* from, int places, uint32_t* out, int& bad, uint32_t dataEnd) {
    constexpr int kMost = kMostPrints;
    Image i{};
    bad = -1;
    if (printCount > kMost || !read(image, i)) return false;
    i.dataEnd = dataEnd ? dataEnd : i.size;
    uint32_t found[kMost] = {};
    int times[kMost] = {};
    for (uint32_t o = 0; o + 12 <= i.listSize; o += 12) {
        const uint32_t f = at<uint32_t>(image + i.list + o), end = at<uint32_t>(image + i.list + o + 4);
        if (f < i.code || end > i.codeEnd || end <= f) continue;
        for (int p = 0; p < printCount; p++) {
            if (prints[p].size == end - f && prints[p].upTo <= end - f && sumOf(i, f, prints[p].upTo) == prints[p].sum) found[p] = f, times[p]++;
        }
    }
    for (int p = 0; p < printCount; p++)
        if (times[p] != 1) return bad = p, false;
    bad = -2;
    for (int k = 0; k < places; k++) {
        const From& w = from[k];
        if (w.print < 0 || w.print >= printCount || (w.at && w.at + 4 > prints[w.print].size)) return false;
        const int64_t to = w.at ? int64_t(found[w.print]) + w.at + 4 + at<int32_t>(image + found[w.print] + w.at) : found[w.print];
        if (to <= 0 || to >= i.size) return false;
        out[k] = static_cast<uint32_t>(to);
    }
    return true;
}

}  // namespace find
