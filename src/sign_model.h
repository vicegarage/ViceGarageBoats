// The models of the signs at the boat shops: a board and a post, each one box, and for each the list that makes it known to the game. Made here
// word by word, with nothing of the game's in it: the words below only say how the game's format is laid out. No game calls, no files.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace signs {

using Bytes = std::vector<uint8_t>;

// The game's keys of a name: 64 bits (murmur3) and 32 bits (joaat).
constexpr uint32_t key32(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) h += static_cast<uint8_t>(*s), h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}
inline uint64_t key64(const char* s) {
    const auto rot = [](uint64_t x, int r) { return x << r | x >> (64 - r); };
    const auto mix = [](uint64_t k) { return k ^= k >> 33, k *= 0xFF51AFD7ED558CCDull, k ^= k >> 33, k *= 0xC4CEB9FE1A85EC53ull, k ^ k >> 33; };
    constexpr uint64_t c1 = 0x87C37B91114253D5ull, c2 = 0x4CF5AD432745937Full;
    const size_t n = strlen(s), whole = n / 16 * 16;
    uint64_t a = 0, b = 0, k[2];
    for (size_t i = 0; i < whole; i += 16) {
        memcpy(k, s + i, 16);
        a ^= rot(k[0] * c1, 31) * c2, a = (rot(a, 27) + b) * 5 + 0x52DCE729;
        b ^= rot(k[1] * c2, 33) * c1, b = (rot(b, 31) + a) * 5 + 0x38495AB5;
    }
    k[0] = k[1] = 0, memcpy(k, s + whole, n - whole);
    b ^= rot(k[1] * c2, 33) * c1, a ^= rot(k[0] * c1, 31) * c2;
    a ^= n, b ^= n, a += b, b += a, a = mix(a), b = mix(b);
    return a + b;
}

constexpr char kFace[] = "vg_rubntug_face_74062";  // our picture: its key comes after every key of the game's store, where VISE adds it
struct Box {
    const char* name;
    float lo[3], hi[3];
    bool face;  // the picture on the side that looks along -y; everything else is the plain slate of a spot in it
};
inline constexpr Box kBoard{"vg_rubntug_panel", {-2, -.02f, 0}, {2, .02f, 2}, true};
inline constexpr Box kPost{"vg_rubntug_post", {-.05f, -.05f, 0}, {.05f, .05f, 4}, false};
constexpr float kPlain[] = {.7252f, .8886f, .7292f, .8926f};  // left, top, right, bottom of that spot, of 1
constexpr float kSeen = 300;                                   // m from which it is drawn

// A model of one box, one material and the names of its inputs.
inline constexpr uint32_t kModelWords[] = {  // place, number of words, words
    0x8, 3, 0x500009B0, 0, 0x50000860,
    0x50, 1, 0x50000A50,
    0x70, 5, 0x461C3800, 0x461C3800, 0x461C3800, 0x461C3800, 0xFF01,
    0xA8, 5, 0x50000920, 0, 0x50000560, 0, 0x103,
    0xE0, 113, 0x601, 0x8000037, 0xC8E8C282, 0, 0x739E3D0D, 4, 0x2C8D7182, 8, 0xCD27763, 0xC, 0xC6F46E79, 0x10, 0x1E77BF4C, 0x14, 0xFDD796CF,
        0x800003, 0x407F8395, 0x800803, 0x9220E886, 0x1001003, 0x295D6036, 0x402003, 0x408E3B3C, 0x402403, 0xCD1C47B3, 0x402803, 0x98C98378, 0x402C03,
        0xBCDFE0E9, 0x403003, 0x58A8634F, 0x403403, 0x52894254, 0x403803, 0x8F296EC1, 0x403C03, 0xB5FE3ACB, 0x404003, 0x8B8582AC, 0x404403,
        0xFF11711D, 0xC05003, 0xF08653A5, 0x1006003, 0x48A892C5, 0x407003, 0x9FE5F2B2, 0x407403, 0xD6659424, 0x407803, 0x3E9E055F, 0x407C03,
        0x37120671, 0x408003, 0x3942822D, 0x408403, 0x1B5A9556, 0x408803, 0xF6712B81, 0x408C03, 0xC68DC426, 0x409003, 0xE9437406, 0x409403,
        0xA6934C16, 0x409803, 0xA31BF40F, 0x409C03, 0x5CE9B178, 0x40A003, 0x42A8B79, 0x40A403, 0xD87B4F49, 0x40A803, 0xFB382D27, 0x40AC03, 0x381999F3,
        0x40B003, 0x73511514, 0x40B403, 0xB1B16AAF, 0xC0C003, 0x88A4EF3, 0x40CC03, 0x6022028B, 0x100D003, 0x8FA99D25, 0x40E003, 0x24FFD0A6, 0x40E403,
        0xA0C4E2D4, 0x40E803, 0x5698FF22, 0x40EC03, 0xC21F39D4, 0x40F003, 0xC5101D8D, 0x40F403, 0x7068D742, 0x40F803, 0xA2B41C3C, 0x40FC03, 0xA5F0620,
        0x410003, 0x85FFF0BD, 0x410403, 0x8AA471C5, 0x410803, 0xB4830056, 0x410C03, 0xA6B9E97A, 0xC11003, 0x500002A8,
    0x2B0, 14, 0x3F800000, 0x3F800000, 0xBF800000, 0xBF800000, 0xBF800000, 0xBF800000, 0, 0x3F800000, 0, 0xBF800000, 0x3E4CCCCD, 0, 0, 0xBE99999A,
    0x2F8, 1, 0x3F800000,
    0x308, 5, 0x3F800000, 0x3F800000, 0x3F800000, 0, 0x3D4CCCCD,
    0x334, 1, 0x3F800000,
    0x344, 1, 0x3F800000,
    0x354, 1, 0x40000000,
    0x368, 3, 0x3F800000, 0x3F800000, 0x3F800000,
    0x380, 4, 0x41C00000, 0x41C00000, 0xBF800000, 0xBF800000,
    0x3B8, 7, 0xE4E4E4E4, 0xFFAA5500, 0, 0, 0x50000630, 0, 0x50000680,
    0x3E8, 3, 0x500006D0, 0, 0x50000720,
    0x420, 54, 0x80, 0x80, 0x80, 0x80, 0x140, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
        0x80, 0x80, 0x1A0, 0x80, 0x80, 0x80, 0x200, 0x260, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
        0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 8, 4,
    0x508, 2, 4, 0x404,
    0x524, 2, 0x10, 0x29,
    0x53C, 2, 0x1C, 0x2626,
    0x558, 21, 0x6061, 0, 0x50000A70, 0, 0x40004, 0, 0x50000A98, 0, 0x10001, 0, 0x50000A9C, 0, 0x10001, 0, 0x50000AA0, 0, 0x10001, 0, 0x50000810, 0,
        0x10001,
    0x5D8, 5, 0x20, 0x80004, 0x1380, 0, 0x600002C0,
    0x5F8, 1, 0x50000610,
    0x620, 2, 0xFFFF0214, 0xFFFFFFFF,
    0x640, 1, 0x980,
    0x660, 6, 0x500009E0, 0, 0, 0x10001, 0x100FF, 0x10000,
    0x690, 1, 0x980,
    0x6B0, 6, 0x50000A00, 0, 0, 0x10001, 0x100FF, 0x10000,
    0x6E0, 1, 0x980,
    0x700, 6, 0x50000A20, 0, 0, 0x10001, 0x100FF, 0x10000,
    0x730, 1, 0x980,
    0x750, 6, 0x50000A40, 0, 0, 0x10001, 0x100FF, 0x10000,
    0x778, 1, 0x500007C0,
    0x7A0, 5, 0xBF7EAE00, 0x4C8A85B4, 0, 0, 0x50000970,
    0x7C8, 5, 0xB0, 0x90004, 0x1601, 0, 0x60000000,
    0x7E8, 1, 0x50000990,
    0x800, 1, 0x50000420,
    0x830, 1, 0xBF7FFFFF,
    0x844, 6, 0xBF7FFFFF, 0x2D23179F, 0, 0, 0x2D23179F, 0x3F800000,
    0x870, 3, 0x50000A80, 0, 0x10001,
    0x8A0, 5, 0x15305BEC, 0x6D657461, 0x500002A0, 0, 0x500003C8,
    0x8C0, 1, 0x500000E0,
    0x8D8, 11, 0x1788000, 0xFF01, 0, 0, 0x50000A90, 0, 0x10001, 0x10000, 0x50000950, 0, 0x50000A60,
    0x910, 2, 0x2400, 0x102FF,
    0x970, 4, 0x500005D0, 0, 0xC0001, 0x1800,
    0x9A0, 2, 0xFFFF0214, 0xFFFFFFFF,
    0x9B8, 1, 0x101,
    0x9D0, 1, 6,
    0x9E0, 1, 0x500009D5,
    0x9F0, 27, 6, 0, 0xB2307B84, 0, 0x500009F5, 0, 0xCC65CBEE, 0x59932052, 6, 0, 0xA082D829, 0, 0x50000A15, 0, 0x3A15DC75, 0xAA3EEFF2, 6, 0,
        0x46D71847, 0, 0x50000A35, 0, 0xCA6C6FD5, 0x984614F3, 0x50000A88, 0, 0x10001,
    0xA80, 9, 0x500008A0, 0, 0x500008E0, 0, 0x50000770, 0, 0x10000, 0x10000, 0x10000,
    0xAB0, 5, 0x4042, 0xD026, 0xA021, 0x10028, 0x13028,
    0xB0C, 1, 0x200,
    0xB1C, 1, 1,
    0xB2C, 5, 0x40800000, 0xFF, 0xFFFFFFFF, 0xFF, 0xFFFF,
    0xB4C, 65, 0xFFFF0000, 0, 0, 0xFF, 0xFFFF, 0xFFFFFFFF, 0xFFFF, 0xFFFFFF00, 0, 0xFF, 0xFFFFFFFF, 0, 0xFFFF0000, 0xFFFFFF00, 0xFFFF0000, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFF, 0xFFFF, 0xFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFF, 0xFFFFFF00, 0, 0xFFFFFFFF, 0xFFFF, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFFFFFF00, 0xFFFF0000, 0, 0xFFFF0000, 0, 0, 0xFFFFFF00, 0, 0xFFFFFF00, 0xFFFF0000, 0x900FFFFF, 0x900FFFFF, 0x900FFFFF,
        0x900FFFFF, 0x80000200, 0x80000200, 0x80000200, 0x80000200, 0xA00FFE00, 0xA00FFE00, 0xA00FFE00, 0xA00FFE00, 0xAFF803FF, 0xAFF803FF,
        0xAFF803FF, 0xAFF803FF, 0x90080200, 0x90080200, 0x90080200, 0x90080200, 0xAFF80000, 0xAFF80000, 0xAFF80000, 0xAFF80000,
    0xD10, 55, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000,
        0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000,
        0x20000000, 0x20000000, 0x80000001, 0xC, 0x18, 0x37080597, 0, 0x7FF800, 0x808, 0x8080, 0x182, 0x18284, 0x10386, 0x28488, 0x2058A, 0x3868C,
        0x3078E, 0x48890, 0x40992, 0x58A94, 0x50B96, 0x10000, 0x30002, 0x50004, 0x70006, 0x90008, 0xB000A, 0xD000C, 0xF000E, 0x110010, 0x130012,
        0x150014, 0x170016,
};
// A list of one model, with the description of its own fields that every such file carries.
inline constexpr uint32_t kListWords[] = {  // place, number of words, words
    0x8, 19, 0x500001F0, 0, 0x50524430, 0x7A, 0, 0, 2, 0, 0x500005E0, 0, 0x500006D0, 0, 0x50000120, 0, 0x500003D8, 0, 0x20003, 5, 0x50000700,
    0x90, 1, 0x1120000,
    0xC8, 3, 0x1120000, 0x10, 0x41200000,
    0xE4, 1, 2,
    0x110, 1, 3,
    0x120, 19, 0x188A37EF, 0x30, 0x500001C0, 0, 0xD98BB561, 0x50, 0x50000170, 0, 7, 0x10, 0x50000208, 0, 0x4A, 4, 0x50000218, 0, 0x82D6FC83, 0xB8,
        0x50000060,
    0x188, 3, 3, 0, 0x10001,
    0x1C8, 1, 0x3D73B719,
    0x1E0, 3, 4, 0, 0x10001,
    0x1F8, 1, 1,
    0x208, 5, 5, 0, 1, 0, 0x2B7CB54A,
    0x228, 204, 0x8BFB6095, 8, 0x54F, 0, 0x3594390A, 0x10, 0x24F, 0, 0x4101BA4D, 0x18, 0x64F, 0, 0x99D56B7B, 0x20, 0x34F, 0, 0xD76AC020, 0x28, 0x74F,
        0, 0xC067A638, 0x30, 0x17, 0, 0xBF74DFA7, 0x38, 0x21, 0, 0x6C1523E4, 0x3C, 0x15, 0, 0xD9EF8236, 0x40, 0x32, 0, 0xE78AA618, 0x4C, 0x32, 0,
        0xD61872FF, 0x58, 0x32, 0, 0x82E8C5DE, 0x64, 0x21, 0, 0x67D26872, 0x68, 0x15, 0, 0x8F215E15, 0x6C, 0x15, 0, 0xAD5D5B4C, 0x70, 0x21, 0,
        0x66D9CB52, 0x74, 0x4A, 0, 0xE6E17F14, 0x78, 0x4A, 0, 0x19471791, 0x7C, 0x4A, 0, 0xD3C717FC, 0x80, 0x4A, 0, 0x69004B2, 0x84, 0x62, 0x76BAF7C7,
        0x9A77C7C5, 0x88, 0x4A, 0, 0x96B4753E, 0x8C, 0x4A, 0, 0x100, 0, 7, 0, 0xF17E7F28, 0x90, 0x160052, 0, 0x9A7B6E6D, 0xA0, 0x17, 0, 0x1B60404D,
        0xA8, 8, 0, 0x7D164A8, 0xB0, 0x62, 0x79525DA, 4, 0x101, 0x60, 0x204, 0x30, 0x207, 0x20, 0x209, 0x20, 0x62BF36D1, 0xA78B1DC9, 0x7FA551E2,
        0x98D52208, 0xA4D27425, 0x321B5BAD, 0x92E3ED27, 0x3277DC84, 0xC9CD6E4B, 0xE96FFC7E, 0x32F57F3A, 0x8E9B512D, 0xCDD80FF1, 0xF22EAA36,
        0xE21458D0, 0x7538799A, 0x6FEB4AA, 0x84EBF68B, 0xC03BFAA5, 0x65BDAFBA, 0x891756A4, 0xB49D7349, 0xDDEEC1CF, 0xE64F58C0, 0xE8AF3197, 0x8B185375,
        0x28CE611D, 0x8F40C914, 0x79DCF8CF, 0xF0A053B6, 0xD0E8CDBE, 0x3B0DE3ED, 0x6E95D26C, 0x430307CA, 0x65D0F48C, 0xC5E41163, 0x5C135C17,
        0xEA433D98, 0x36DA6F58, 0xD31C9DD3, 0x444B9DEE, 0x972E81CF, 0x2F6F5803, 0x1C867566, 0x5C135C17, 0xEA433D98, 0x36DA6F58, 0xD31C9DD3,
        0x444B9DEE, 0x972E81CF, 0x2F6F5803, 0x1C867566, 0x100, 0, 7, 0, 0xF17E7F28, 8, 0x52, 0, 0x100, 0, 7, 0, 0x18A3B1B, 0x18, 0x20052, 0,
        0xE6E17F14, 0x28, 0x4A, 0, 0x100, 0, 0x4A, 0, 0x3C6F8844, 0x30, 0x50052, 0, 0x100, 0, 5, 0x46AD6DFF, 0x65E9D4EB, 0x40, 0x70052,
    0x568, 107, 0x9B931532, 0, 1, 0, 0xAD1EED63, 0, 2, 0, 0x19341C87, 0, 3, 0, 0x7CD164E4, 0, 4, 0, 0x70069A13, 0, 5, 0, 0x2BE5C1FB, 0, 6, 0,
        0x65D4F74A, 0, 7, 0, 0x830170E5, 0, 0xD98BB561, 0x5F69E035, 0x300, 0, 0x500004CC, 0, 0x50, 0x90000, 0x82D6FC83, 0x5EA0EAC2, 0x300, 0,
        0x50000228, 0, 0xB8, 0x1B0000, 0x188A37EF, 0x893F0E24, 0x400, 0, 0x50000690, 0, 0x30, 0x40000, 0, 0, 0xB4F1FED, 0, 1, 0, 0x22097FE7, 0, 2, 0,
        0x7C0CB71, 0, 3, 0, 0x5E2F6A14, 0, 4, 0, 0xF8051E71, 0, 0xE6E17F14, 8, 0x4A, 0, 0xD8950703, 0x10, 0x33, 0, 0x100, 0, 0x4A, 0, 0xC53812FF,
        0x20, 0x20052, 0, 0x76BAF7C7, 0x5D19BE6B, 0x50000640, 0, 5, 0, 0x79525DA, 0xB80EC510, 0x50000560, 0, 8, 0, 1, 0x3170C5A1, 0x4D8C5CC2,
        0x5EF896AC, 0xF78C2E3A,
};

inline Bytes laidOut(const uint32_t* w, size_t count, size_t size) {
    Bytes d(size);
    for (size_t i = 0; i + 2 <= count; i += 2 + w[i + 1]) memcpy(&d[w[i]], w + i + 2, 4 * w[i + 1]);
    return d;
}
template <class T>
void put(Bytes& d, size_t at, T v) { memcpy(&d[at], &v, sizeof(v)); }
// The game's container: sizes of the two parts, then the data in blocks of "deflate" that are stored as they are.
inline Bytes packed(uint32_t version, uint32_t first, uint32_t second, const Bytes& d) {
    Bytes o(16);
    memcpy(o.data(), "RSC8", 4), put(o, 4, version), put(o, 8, first | version >> 4), put(o, 12, second | (version & 15));
    const uint16_t n = static_cast<uint16_t>(d.size()), no = static_cast<uint16_t>(~n);  // well under 64 KB
    o.push_back(1);
    for (const uint16_t v : {n, no}) o.push_back(static_cast<uint8_t>(v)), o.push_back(static_cast<uint8_t>(v >> 8));
    o.insert(o.end(), d.begin(), d.end());
    return o;
}
struct Round { float x, y, z, r; };
inline Round around(const Box& b) {
    const float x = b.hi[0] - b.lo[0], y = b.hi[1] - b.lo[1], z = b.hi[2] - b.lo[2];
    return {(b.lo[0] + b.hi[0]) / 2, (b.lo[1] + b.hi[1]) / 2, (b.lo[2] + b.hi[2]) / 2, std::sqrt(x * x + y * y + z * z) / 2};
}
// The size the game is told, by which it leaves out what is off the screen. A sign made bigger in the game keeps it, and vanished with a part
// still in the picture (the user, 2026-12-23): so it is that of a sign four times as big.
inline Box roomy(const Box& b) {
    Box o = b;
    for (int i = 0; i < 3; i++) o.lo[i] *= 4, o.hi[i] *= 4;
    return o;
}
inline void corners(Bytes& d, size_t lo, size_t hi, const Box& b) { memcpy(&d[lo], b.lo, 12), memcpy(&d[hi], b.hi, 12); }

// A number of 16 bits (half precision), for .001 to 60000.
inline uint16_t half(float v) {
    int e;
    const float m = std::frexp(v, &e);  // .5 to 1
    return static_cast<uint16_t>((e + 14) << 10 | (static_cast<int>(m * 2048) - 1024));
}
// NAME.zdr
inline Bytes model(const Box& b) {
    constexpr uint32_t kFirst = 0xAB0, kSecond = 0x340;  // the second part is what the graphics card reads
    Bytes d = laidOut(kModelWords, sizeof(kModelWords) / 4, kFirst + kSecond);
    const float x = b.hi[0] - b.lo[0], y = b.hi[1] - b.lo[1], z = b.hi[2] - b.lo[2];
    const Box room = roomy(b);
    put(d, 0x20, around(room));
    corners(d, 0x30, 0x40, room), corners(d, 0x810, 0x820, room), corners(d, 0x950, 0x960, room);
    put(d, 0x95C, room.lo[0]), put(d, 0x96C, room.hi[0]);
    strcpy(reinterpret_cast<char*>(&d[0x920]), b.name), strcat(reinterpret_cast<char*>(&d[0x920]), ".#dr");
    put(d, 0x9D8, key32(kFace)), put(d, 0x9E8, key64(kFace));
    // How many square metres the whole picture covers: the game chooses by it how sharp a picture it loads. Truly 8, and then from 25 m on it
    // keeps none and the board is grey; with this much it is there as far as the board is drawn (seen 2026-12-22).
    put(d, 0xA70, 20000.f);
    // where the box's corners are: a start and a step for each of z, x, y
    const float from[] = {b.lo[2], b.lo[0], b.lo[1]}, step[] = {z / (1 << 24), x / (1 << 24), y / (1 << 16)};
    memcpy(&d[kFirst + 0x60], from, 12), memcpy(&d[kFirst + 0x70], step, 12);
    // The same once more for the graphics card, how far round its middle the model reaches: with the .44 m of the model this layout is from, a sign
    // vanished as soon as its middle was off the screen.
    put(d, kFirst + 0x2CE, half(around(room).r));
    // six sides of four corners: white, and the place in the picture (8192 = 1)
    constexpr int kTurn[2][4][2] = {{{1, 0}, {1, 1}, {0, 1}, {0, 0}}, {{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
    constexpr float kWhole[] = {.001f, .001f, .999f, .999f};
    for (int side = 0; side < 6; side++)
        for (int k = 0; k < 4; k++) {
            const float* p = b.face && side == 1 ? kWhole : kPlain;
            const int* c = kTurn[side != 0][k];
            const size_t at = 4 * (4 * side + k);
            put(d, kFirst + 0x1A0 + at, 0xFFFFFFFFu);
            put(d, kFirst + 0x200 + at, static_cast<int16_t>(std::lround((c[0] ? p[2] : p[0]) * 8192)));
            put(d, kFirst + 0x202 + at, static_cast<int16_t>(std::lround((c[1] ? p[1] : p[3]) * 8192)));
        }
    return packed(177, kFirst, kSecond, d);
}
// NAME_types.ztyp
inline Bytes list(const Box& b) {
    Bytes d = laidOut(kListWords, sizeof(kListWords) / 4, 0x720);
    constexpr size_t e = 0x60;  // the one entry
    char other[64];
    const uint64_t key = key64(b.name);
    const uint32_t small = key32(b.name);
    put(d, e + 0x08, key), put(d, e + 0x20, key), put(d, e + 0x38, kSeen);
    put(d, e + 0x10, key64(strcat(strcpy(other, b.name), "_bounds")));
    const uint64_t id = key64(strcat(strcpy(other, b.name), "_guid"));
    put(d, e + 0xA0, id), put(d, e + 0xA8, id);
    corners(d, e + 0x40, e + 0x4C, roomy(b)), put(d, e + 0x58, around(roomy(b)));
    for (const size_t at : {0x74, 0x78, 0x80, 0x88}) put(d, e + at, small);
    return packed(3, 0x720, 0, d);
}

}  // namespace signs
