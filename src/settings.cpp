#include "settings.h"

#include <windows.h>

#include <cstdio>
#include <cstring>

#include "sale.h"

namespace settings {

Settings defaults() {
    Settings s{{}, kRegisterPercent, 1, 0};
    for (int i = 0; i < marinas::kCount; i++) s.dollars[i] = marinas::kAll[i].dollars;
    return s;
}

// The file speaks of homes, 2 to 5, as the player knows them: those are the first four marinas. Brian's comes with home 2 as another does already, and goes by its name.
constexpr int kByHome = 4;
static_assert(marinas::kCount == kByHome + 1);
Settings read(const std::string& text) {
    Settings s = defaults();
    for (size_t from = 0; from < text.size();) {
        size_t to = text.find('\n', from);
        if (to == std::string::npos) to = text.size();
        const std::string line = text.substr(from, to - from);
        from = to + 1;
        int home;
        long long dollars;
        char word[4];
        if (sscanf_s(line.c_str(), " price home %d = %lld", &home, &dollars) == 2) {
            if (home >= 2 && home < 2 + kByHome && dollars >= 0 && dollars <= sale::kMostDollars) s.dollars[home - 2] = static_cast<uint32_t>(dollars);
        } else if (sscanf_s(line.c_str(), " price Brian's Marina = %lld", &dollars) == 1) {
            if (dollars >= 0 && dollars <= sale::kMostDollars) s.dollars[kByHome] = static_cast<uint32_t>(dollars);
        } else if (char free[64]; sscanf_s(line.c_str(), " get for free = %63[^\r\n]", free, static_cast<unsigned>(sizeof(free))) == 1) {
            uint32_t give = 0;  // "all", "none", or homes and Brian: 2, 5, Brian
            bool sense = true;
            if (!strncmp(free, "all", 3)) give = (1u << marinas::kCount) - 1;
            else if (strncmp(free, "none", 4))
                for (const char* c = free; *c; c++)
                    if (!strncmp(c, "Brian", 5)) give |= 1u << kByHome, c += 4;
                    else if (*c >= '2' && *c < '2' + kByHome) give |= 1u << (*c - '2');
                    else if (*c != ' ' && *c != ',') sense = false;
            if (sense) s.give = give;
        } else if (sscanf_s(line.c_str(), " registering = %lld", &dollars) == 1) {
            if (dollars >= 0 && dollars <= sale::kMostPercent) s.registering = static_cast<uint32_t>(dollars);
        } else if (sscanf_s(line.c_str(), " fuel = %3s", word, static_cast<unsigned>(sizeof(word))) == 1) {
            if (!strcmp(word, "on") || !strcmp(word, "off")) s.fuel = word[1] == 'n';
        }
    }
    return s;
}

bool complete(const std::string& text) { return text.find("get for free") != std::string::npos && text.find("price Brian's Marina") != std::string::npos; }
bool isFree(const Settings& s, int marina) { return marina >= 0 && marina < marinas::kCount && ((s.give >> marina & 1) || !s.dollars[marina]); }

std::string write(const Settings& s) {
    char b[1400];
    int n = snprintf(b, sizeof(b), "; ViceGarageBoats. The marinas by the home they come with, 2 to 5. Change this file with the game closed.\r\n");
    n += snprintf(b + n, sizeof(b) - n, "; What each marina costs in the realty app, up to %u. 0: yours for free.\r\n", sale::kMostDollars);
    for (int i = 0; i < kByHome; i++) n += snprintf(b + n, sizeof(b) - n, "price home %d = %u\r\n", i + 2, s.dollars[i]);
    n += snprintf(b + n, sizeof(b) - n, "; Brian's Marina comes with home 2 as well.\r\nprice Brian's Marina = %u\r\n", s.dollars[kByHome]);
    n += snprintf(b + n, sizeof(b) - n, "; Marinas that are yours without buying, in every save you play: none, all, or homes as in 2, 5.\r\n; A home stands for its marina above, Brian for Brian's Marina: 2, Brian.\r\nget for free = ");
    if (!s.give) n += snprintf(b + n, sizeof(b) - n, "none");
    else if (s.give == (1u << marinas::kCount) - 1) n += snprintf(b + n, sizeof(b) - n, "all");
    else
        for (int i = 0, any = 0; i < marinas::kCount; i++)
            if (s.give >> i & 1) n += i < kByHome ? snprintf(b + n, sizeof(b) - n, "%s%d", any++ ? ", " : "", i + 2) : snprintf(b + n, sizeof(b) - n, "%sBrian", any++ ? ", " : "");
    n += snprintf(b + n, sizeof(b) - n, "\r\n; What registering a boat costs, up to %u%%. 100%% is what the game asks for a car of its price. Also in the ViceGarage app.\r\nregistering = %u%%\r\n", sale::kMostPercent, s.registering);
    snprintf(b + n, sizeof(b) - n, "; Whether boats use up fuel: on or off. Also in the ViceGarage app.\r\nfuel = %s\r\n", s.fuel ? "on" : "off");
    return b;
}

namespace {
SRWLOCK g_lock = SRWLOCK_INIT;
Settings g_now = defaults();
bool g_changed = false;
std::wstring g_file, g_folder;
}  // namespace

void load(void* module) {
    wchar_t p[MAX_PATH] = {};
    GetModuleFileNameW(static_cast<HMODULE>(module), p, MAX_PATH);
    std::wstring folder(p);
    folder.resize(folder.find_last_of(L'\\'));
    const std::wstring hot = L"\\.vise-hot";  // VISE runs a copy of the plugin out of a folder below its plugins folder
    if (folder.size() > hot.size() && !_wcsicmp(folder.c_str() + folder.size() - hot.size(), hot.c_str())) folder.resize(folder.size() - hot.size());
    g_folder = folder;
    g_file = folder + L"\\ViceGarageBoats.ini";
    FILE* f = nullptr;
    if (_wfopen_s(&f, g_file.c_str(), L"rb") || !f) {
        g_changed = GetFileAttributesW(g_file.c_str()) == INVALID_FILE_ATTRIBUTES;  // none yet: written with the defaults, so there is something to change
        return;
    }
    char b[4096];
    const size_t n = fread(b, 1, sizeof(b), f);
    fclose(f);
    const std::string text(b, n);
    const Settings s = read(text);
    AcquireSRWLockExclusive(&g_lock);
    g_now = s;
    g_changed = !complete(text);  // it gets the lines it lacks
    ReleaseSRWLockExclusive(&g_lock);
}

const std::wstring& folder() { return g_folder; }

Settings now() {
    AcquireSRWLockShared(&g_lock);
    const Settings s = g_now;
    ReleaseSRWLockShared(&g_lock);
    return s;
}

void set(const Settings& s) {
    AcquireSRWLockExclusive(&g_lock);
    if (memcmp(&s, &g_now, sizeof(s))) g_now = s, g_changed = true;
    ReleaseSRWLockExclusive(&g_lock);
}

void save() {
    AcquireSRWLockExclusive(&g_lock);
    const bool changed = g_changed;
    const Settings s = g_now;
    g_changed = false;
    ReleaseSRWLockExclusive(&g_lock);
    if (!changed || g_file.empty()) return;
    const std::wstring fresh = g_file + L".new";  // whole or not at all
    FILE* f = nullptr;
    if (_wfopen_s(&f, fresh.c_str(), L"wb") || !f) return;
    const std::string text = write(s);
    const bool whole = fwrite(text.data(), 1, text.size(), f) == text.size();
    if (fclose(f) == 0 && whole) MoveFileExW(fresh.c_str(), g_file.c_str(), MOVEFILE_REPLACE_EXISTING);
}
}  // namespace settings
