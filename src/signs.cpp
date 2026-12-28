#include "signs.h"

#include <windows.h>
#include <winioctl.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "game.h"
#include "game_calls.h"
#include "script_file.h"
#include "shops.h"
#include "sign_model.h"
#include "wrap.h"

namespace signs {
namespace {

using Path = std::wstring;
constexpr wchar_t kStore[] = L"\\data\\ttdb\\maps\\ttdb_maps_7_7.ttpf";  // the game's store of pictures that ours is added to, in memory only
constexpr char kStoreName[] = "data\\ttdb\\maps\\ttdb_maps_7_7.ttpf";

bool g_written = false, g_wrap = false;
Path g_log;

bool there(const Path& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
Path folderOf(const Path& p) { const size_t cut = p.find_last_of(L"\\/"); return cut == Path::npos ? L"" : p.substr(0, cut); }
void makeFolders(const Path& p) {
    if (p.size() < 4 || there(p)) return;
    makeFolders(folderOf(p)), CreateDirectoryW(p.c_str(), nullptr);
}
struct File {
    HANDLE h;
    File(const Path& p, bool write) : h(CreateFileW(p.c_str(), write ? GENERIC_READ | GENERIC_WRITE : GENERIC_READ, write ? FILE_SHARE_READ : FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                                nullptr, write ? CREATE_ALWAYS : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)) {}
    ~File() { if (*this) CloseHandle(h); }
    File(const File&) = delete;
    explicit operator bool() const { return h != INVALID_HANDLE_VALUE; }
    int64_t size() const { LARGE_INTEGER n{}; return GetFileSizeEx(h, &n) ? n.QuadPart : -1; }
    bool read(void* to, size_t n) const { DWORD got = 0; return ReadFile(h, to, static_cast<DWORD>(n), &got, nullptr) && got == n; }
    bool write(const void* from, size_t n) const { DWORD put = 0; return WriteFile(h, from, static_cast<DWORD>(n), &put, nullptr) && put == n; }
};
bool holds(const Path& p, const Bytes& d, int64_t size) {
    const File f(p, false);
    Bytes was(d.size());
    return f && f.size() == size && f.read(was.data(), was.size()) && was == d;
}
bool keep(const Path& p, const Bytes& d) {  // written only when it is not there yet as it should be
    if (holds(p, d, static_cast<int64_t>(d.size()))) return true;
    makeFolders(folderOf(p));
    const File f(p, true);
    return f && f.write(d.data(), d.size());
}

// The game's folder: what the launcher was told to run, or next to it.
Path gameFolder(const Path& base) {
    wchar_t env[MAX_PATH] = L"";
    if (GetEnvironmentVariableW(L"LARP_GAME_DIR", env, MAX_PATH) && there(Path(env) + kStore)) return env;
    const Path line = GetCommandLineW();
    for (size_t i = 0; i < line.size();) {
        while (i < line.size() && line[i] == L' ') i++;
        const bool quoted = i < line.size() && line[i] == L'"';
        const size_t from = i + quoted, to = std::min(line.find(quoted ? L'"' : L' ', from), line.size());
        const Path word = line.substr(from, to - from);
        if (const Path dir = folderOf(word); !dir.empty() && there(dir + kStore)) return dir;
        if (there(word + kStore)) return word;
        i = to + 1;
    }
    return there(base + kStore) ? base : there(base + L"\\game" + kStore) ? base + L"\\game" : L"";
}
// The start of the game's store: the table of its blocks and the list of its pictures. Empty when it is not what this was made for.
Bytes indexOf(const File& f) {
    Bytes d(24);
    if (!f || !f.read(d.data(), 24) || memcmp(d.data(), "RDS5", 4)) return {};
    uint32_t blocks = 0, head[4];
    memcpy(&blocks, &d[4], 4);
    if (blocks > 1000000) return {};
    const size_t at = (24 + blocks * 8 + 255) & ~size_t{255};
    d.resize(at + 16);
    if (!f.read(&d[24], d.size() - 24) || memcmp(&d[at], "ETPF", 4)) return {};
    memcpy(head, &d[at], 16);
    const size_t pictures = head[2];
    if (!pictures || pictures > 1000000) return {};
    d.resize(at + 16 + pictures * 24);
    if (!f.read(&d[at + 16], pictures * 24)) return {};
    uint64_t last = 0;
    memcpy(&last, &d[d.size() - 8], 8);
    if (key64(kFace) <= last) return {};  // ours must come after them all
    d.resize((d.size() + 4095) & ~size_t{4095});
    return d;
}
// vise-textures 0.1.0 reads the game's stores only from beside the launcher's program or from "game" beside the plugins folder's own copies: with the
// game elsewhere it finds none and stays off. So it gets a stand-in there: a file as long as the game's of which only the index is filled in and takes
// room on the disk. The index is read from the player's own game; the game itself never opens the stand-in.
const char* standIn(const Path& base, const Path& plugins) {
    if (there(base + L"\\data\\ttdb")) return nullptr;  // found without help
    const Path game = gameFolder(base);
    if (game.empty()) return "the game's folder wasn't found";
    const File from(game + kStore, false);
    const Bytes index = indexOf(from);
    if (index.empty()) return "the game's picture store is not what was expected";
    const Path to = plugins + L"\\game" + kStore;
    if (holds(to, index, from.size())) return nullptr;
    if (there(to) && !(GetFileAttributesW(to.c_str()) & FILE_ATTRIBUTE_SPARSE_FILE)) return nullptr;  // somebody's real game folder: not ours to touch
    makeFolders(folderOf(to));
    bool ok = false;
    {
        const File f(to, true);
        DWORD n = 0;
        LARGE_INTEGER end;
        end.QuadPart = from.size();
        ok = f && DeviceIoControl(f.h, FSCTL_SET_SPARSE, nullptr, 0, nullptr, 0, &n, nullptr) && f.write(index.data(), index.size()) &&
             SetFilePointerEx(f.h, end, nullptr, FILE_BEGIN) && SetEndOfFile(f.h);
    }
    if (!ok) DeleteFileW(to.c_str());
    return ok ? nullptr : "this disk can't hold the stand-in for the game's picture store";
}
Bytes resource(int id) {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&resource), &m);
    const HRSRC r = m ? FindResourceW(m, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10)) : nullptr;  // RT_RCDATA
    const HGLOBAL g = r ? LoadResource(m, r) : nullptr;
    const auto* data = g ? static_cast<const uint8_t*>(LockResource(g)) : nullptr;
    return data ? Bytes(data, data + SizeofResource(m, r)) : Bytes();
}
// A square picture in the form vise-textures reads: 512 bytes that say what it is and where it goes, then its data. big: 2048 points wide, else 1024.
Bytes picture(int id, const char* name, bool big) {
    constexpr uint32_t kPieces[] = {0x10000, 0x10000, 0x40000, 0x100000, 0x400000};
    const Bytes data = resource(id);
    const uint32_t size = big ? 0x560000u : 0x160000u, last = big ? 2047 : 1023;
    if (data.size() != size) return {};
    Bytes d(512);
    memcpy(d.data(), "DGTX", 4), put(d, 4, 2u), put(d, 8, 2u), put(d, 12, 4096u);
    put(d, 0x10, key64(name));
    put(d, 0x18, last | last << 14 | (big ? 7u : 6u) << 28), put(d, 0x1C, 0x0020031Bu), put(d, 0x20, 0x000F6D1Cu);  // its size, BC7, its smaller sizes
    put(d, 0x28, size), put(d, 0x2C, big ? 5u : 4u), memcpy(&d[0x30], kPieces, big ? 20 : 16);
    put(d, 0xB0, static_cast<uint16_t>(sizeof(kStoreName) - 1)), memcpy(&d[0xB2], kStoreName, sizeof(kStoreName) - 1);
    d.insert(d.end(), data.begin(), data.end());
    return d;
}

// ---- the signs in the world ----
struct Sign { float x, y, z, deg, scale; bool posts; };  // z: the board's lower edge, or the ground its two posts stand on; deg: 0 looks south; 1: 4 x 2 m
constexpr Sign kSigns[][2] = {
    {{-6365.38f, -6270.42f, 6.7f, 22.5f, 1, false}, {-6339.3f, -6273.5f, 1.71f, 110, 1, true}},
    {{737.97f, -1777.42f, 6.6f, 195, 1, false}, {729.8f, -1746.9f, 1.93f, 195, 1, true}},
    {{-1163.42f, 7633.83f, 8.3f, 155, 1, false}, {-1163.4f, 7668.9f, 2.95f, 155, 1, true}},
    {{-6642.654f, 3035.057f, 6.608f, 133.54f, 1.428f, false}, {-6618.069f, 3067.667f, 2.75f, 217, 1.673f, true}},
    {{-2551.8f, -5828.8f, 6.2f, 180, 1, false}, {-2545.5f, -5752, 2, 180, 1, true}},
};
static_assert(sizeof(kSigns) / sizeof(kSigns[0]) == shops::kCount);
constexpr float kNear = 280, kFar = 320, kStands = 2, kRad = 3.14159265f / 180;  // m; the board's lower edge above the ground on posts

struct Piece { uint64_t model; float x, y, z, deg, scale; calls::Handle made; ULONGLONG asked; int tries; };
Piece g_pieces[6];  // of the shop that has them now: a board and up to two posts for each of its signs
int g_count = 0;
int g_at = -1;
enum class Picture { unknown, there, missing } g_picture = Picture::unknown;

calls::Handle standing(const Piece& p) {  // GET_CLOSEST_OBJECT_OF_TYPE
    calls::Handle h;
    h.a = host::native(0xB6C9BC961EBC05DDull, {calls::two(p.x, p.y), calls::bits(p.z), calls::bits(.2f), p.model, 0, 0}, &h.b);
    return h;
}
void remove(const calls::Handle& h) {  // DELETE_OBJECT
    calls::Handle x = h;
    alignas(16) uint64_t at[2] = {x.a, x.b};
    if (calls::exists(x)) host::native(0x78DD3D9C6CE6EBD9ull, {reinterpret_cast<uint64_t>(at)});
}
void setUp(int shop) {
    g_count = 0;
    for (const Sign& s : kSigns[shop]) {
        const float c = std::cos(s.deg * kRad), n = std::sin(s.deg * kRad);  // the board looks along (n, -c); its length runs along (c, n)
        g_pieces[g_count++] = {key64(kBoard.name), s.x, s.y, s.z + (s.posts ? kStands * s.scale : 0), s.deg, s.scale, {}, 0, 0};
        for (int k = 0; s.posts && k < 2; k++) {
            const float along = (k ? 1.4f : -1.4f) * s.scale, back = .07f * s.scale;
            g_pieces[g_count++] = {key64(kPost.name), s.x + c * along - n * back, s.y + n * along + c * back, s.z - .05f, s.deg, s.scale, {}, 0, 0};
        }
    }
    g_at = shop;
}
// Seen with Tequila 0.7.2 and VISE 1.1.0 and 1.2.0 (2026-12-27).
const char* notServed() {
    return GetModuleHandleW(L"tequila_native.dll") ? "in Tequila's native mode the game doesn't show pictures added through VISE"
                                                   : "VISE's vise-textures doesn't serve the picture (update VISE to 1.0.1 or later; enable_plugin_watch must be off in vise.ini)";
}
// Whether the picture is served: without it the boards would be blank. vise-textures only tells the log, VISE's own file beside it.
Picture served(const char* file) {
    const File f(g_log, false);
    const int64_t size = f ? f.size() : -1;
    if (size <= 0 || size > 64 << 20) return Picture::unknown;
    std::string s(static_cast<size_t>(size), 0);
    if (!f.read(&s[0], s.size())) return Picture::unknown;
    const std::string keys = std::string("served the keys of ") + kStoreName, added = std::string("from ") + file;
    if (s.find(keys) != std::string::npos && s.find(added) != std::string::npos) return Picture::there;
    return s.find("[vise-textures] ") != std::string::npos && s.find("doing nothing") != std::string::npos ? Picture::missing : Picture::unknown;
}
bool pictureThere(ULONGLONG now) {
    static ULONGLONG since = 0, next = 0;
    if (g_picture == Picture::unknown && now >= next) {
        if (!since) since = now;
        next = now + 2000, g_picture = served("vg_rubntug_face.dgtex");
        if (g_picture == Picture::unknown && now - since > 60000) g_picture = Picture::missing;
        if (g_picture == Picture::missing) game::logf("no signs at the boat shops in this session: %s", notServed());
    }
    return g_picture == Picture::there;
}

}  // namespace

bool start() {
    const auto no = [](const char* why) { return game::logf("no signs at the boat shops: %s", why), false; };
    wchar_t at[MAX_PATH];
    const HMODULE core = GetModuleHandleW(L"vise_core.dll");
    if (!core || !GetModuleFileNameW(core, at, MAX_PATH)) return no("VISE's folder wasn't found");
    const Path base = folderOf(at), plugins = base + L"\\plugins";
    g_log = base + L"\\vise.log";
    if (!there(plugins + L"\\vise-vfs.asi") || !there(plugins + L"\\vise-textures.asi")) return no("VISE's vise-vfs.asi or vise-textures.asi is missing");
    const Bytes face = picture(301, kFace, false);
    if (face.empty()) return no("the picture is missing");
    if (const char* why = standIn(base, plugins)) return no(why);
    for (const Path& p : {base + L"\\mods\\textures\\", plugins + L"\\.vise-hot\\mods\\textures\\"})  // the second is where vise-textures 0.1.0 looks
        if (!keep(p + L"vg_rubntug_face.dgtex", face)) return no("the picture can't be written");
    for (const Box* b : {&kBoard, &kPost}) {
        const Path name = base + L"\\mods\\stream\\addon\\" + Path(b->name, b->name + strlen(b->name));
        if (!keep(name + L".zdr", model(*b)) || !keep(name + L"_types.ztyp", list(*b))) return no("the models can't be written");
    }
    g_wrap = [&] {  // the truck's wrap, the same way
        const Bytes sheet = picture(wrap::kResource, wrap::kFace, true);
        bool ok = !sheet.empty();
        for (const Path& p : {base + L"\\mods\\textures\\", plugins + L"\\.vise-hot\\mods\\textures\\"}) ok = ok && keep(p + L"vg_boathoes_wrap.dgtex", sheet);
        for (int i = 0; i < wrap::kCount && ok; i++) {
            const std::string name = std::string("vg_boathoes_wrap_") + wrap::kPieces[i].name;
            const Bytes shell = resource(wrap::kResource + 1 + i), entry = resource(wrap::kResource + 21 + i);
            const Path file = base + L"\\mods\\stream\\addon\\" + Path(name.begin(), name.end());
            ok = !shell.empty() && !entry.empty() && keep(file + L".zdr", shell) && keep(file + L"_types.ztyp", entry);
        }
        return ok;
    }();
    if (!g_wrap) game::logf("no wrap on the delivery truck: it can't be written");
    return g_written = true;
}
bool wrapThere() {
    static Picture known = Picture::unknown;
    if (!g_wrap) return false;
    if (known == Picture::unknown) known = served("vg_boathoes_wrap.dgtex");
    if (known != Picture::there) game::logf("no wrap on the delivery truck: %s", notServed());
    return known == Picture::there;
}

void away() {
    for (int i = 0; g_at >= 0 && i < g_count; i++) {
        Piece& p = g_pieces[i];
        remove(p.made ? p.made : standing(p)), p.made = {};
    }
    g_at = -1;
}
void saveLoaded() { g_at = -1; }  // the game has taken them away with everything else

void frame(float x, float y) {
    static ULONGLONG next = 0;
    const ULONGLONG now = GetTickCount64();
    if (!g_written || now < next) return;
    next = now + 250;
    int shop = -1;
    float d = 1e9f;
    for (int i = 0; i < shops::kCount; i++)
        if (const float m = std::hypot(shops::kAll[i].x - x, shops::kAll[i].y - y); m < d) d = m, shop = i;
    if (g_at >= 0 && (shop != g_at || d > kFar)) away();
    if (d > kNear || !pictureThere(now)) return;
    if (g_at < 0) setUp(shop);
    for (int i = 0; i < g_count; i++) {
        Piece& p = g_pieces[i];
        if (p.made && calls::exists(p.made)) continue;
        if (const calls::Handle h = standing(p); calls::exists(h)) {
            host::native(0x0121BBE16337CEB2ull, {h.a, h.b, 0, calls::bits(p.deg * kRad), 2, 1});  // SET_ENTITY_ROTATION
            host::native(0x294E68AB82610485ull, {h.a, h.b, 1});                                    // FREEZE_ENTITY_POSITION
            if (p.scale != 1) host::native(0xCC3E4B57B7CE42ABull, {h.a, h.b, calls::bits(p.scale)});  // _SET_OBJECT_SCALE
            p.made = h, p.tries = 0;
            continue;
        }
        p.made = {};
        if (p.asked && now - p.asked < 10000) continue;  // one that was asked for can take a while to come
        if (p.tries > 5) {                               // IS_MODEL_VALID is no use here: it says no for models that then come
            g_written = false;
            return game::logf("no signs at the boat shops in this session: their models didn't come"), away();
        }
        p.asked = now, p.tries++;
        const int r = static_cast<int32_t>(host::native(0x5649534543524F31ull, {p.model, calls::two(p.x, p.y), calls::bits(p.z), 0}));  // VISE::_CREATE_OBJECT
        if (r != 1) game::logf("a sign at %s could not be made (%d)", shops::kAll[g_at].name, r);
    }
}

}  // namespace signs
