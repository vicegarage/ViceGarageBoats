#include "settings.h"

#include <windows.h>

#include <cstdio>
#include <cstring>

#include "sale.h"

namespace settings {

Settings defaults() {
    Settings s{{}, kRegisterPercent, 1};
    for (int i = 0; i < marinas::kCount; i++) s.dollars[i] = marinas::kAll[i].dollars;
    return s;
}

// The file speaks of homes, 2 to 5, as the player knows them.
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
            if (home >= 2 && home < 2 + marinas::kCount && dollars >= 0 && dollars <= sale::kMostDollars) s.dollars[home - 2] = static_cast<uint32_t>(dollars);
        } else if (sscanf_s(line.c_str(), " registering = %lld", &dollars) == 1) {
            if (dollars >= 0 && dollars <= sale::kMostPercent) s.registering = static_cast<uint32_t>(dollars);
        } else if (sscanf_s(line.c_str(), " fuel = %3s", word, static_cast<unsigned>(sizeof(word))) == 1) {
            if (!strcmp(word, "on") || !strcmp(word, "off")) s.fuel = word[1] == 'n';
        }
    }
    return s;
}

std::string write(const Settings& s) {
    char b[400];
    int n = snprintf(b, sizeof(b), "; ViceGarageBoats. The marinas by the home they come with, 2 to 5.\r\n");
    for (int i = 0; i < marinas::kCount; i++) n += snprintf(b + n, sizeof(b) - n, "price home %d = %u\r\n", i + 2, s.dollars[i]);
    snprintf(b + n, sizeof(b) - n, "registering = %u%%\r\nfuel = %s\r\n", s.registering, s.fuel ? "on" : "off");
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
    if (_wfopen_s(&f, g_file.c_str(), L"rb") || !f) return;
    char b[4096];
    const size_t n = fread(b, 1, sizeof(b), f);
    fclose(f);
    const Settings s = read(std::string(b, n));
    AcquireSRWLockExclusive(&g_lock);
    g_now = s;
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
