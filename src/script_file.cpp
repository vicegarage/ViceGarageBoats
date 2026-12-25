#include "script_file.h"

#include <cstdio>
#include <cstring>

#include "game.h"
#include "host.h"

namespace {

bool resource(int id, const char*& data, DWORD& size) {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&resource), &m);
    const HRSRC r = m ? FindResourceW(m, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10)) : nullptr;  // RT_RCDATA
    const HGLOBAL g = r ? LoadResource(m, r) : nullptr;
    data = g ? static_cast<const char*>(LockResource(g)) : nullptr;
    size = r ? SizeofResource(m, r) : 0;
    return data && size;
}
bool put(const wchar_t* path, const char* head, const char* body, DWORD size) {
    const HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD n = 0, m = 0;
    const DWORD h = static_cast<DWORD>(strlen(head));
    const bool ok = (!h || (WriteFile(f, head, h, &n, nullptr) && n == h)) && WriteFile(f, body, size, &m, nullptr) && m == size;
    CloseHandle(f);
    return ok;
}

}  // namespace

bool ScriptFile::write(int scriptId, int artId, const wchar_t* name, int moreId) {
    wchar_t dir[MAX_PATH];
    const HMODULE core = GetModuleHandleW(L"vise_core.dll");
    if (!core || !GetModuleFileNameW(core, dir, MAX_PATH)) return game::logf("%ls: VISE's folder wasn't found", name), false;
    if (wchar_t* cut = wcsrchr(dir, L'\\')) *cut = 0;
    wcscat_s(dir, L"\\scripts");
    CreateDirectoryW(dir, nullptr);
    swprintf_s(dir_, L"%s\\%s", dir, name);
    swprintf_s(script_, L"%s\\%s.luau", dir, name);
    CreateDirectoryW(dir_, nullptr);
    const char *script = nullptr, *art = nullptr;
    DWORD scriptSize = 0, artSize = 0;
    char head[260] = "";
    const bool found = resource(scriptId, script, scriptSize) && resource(artId, art, artSize);
    if (found) {  // the game keeps a picture by its name, so a different one needs another name
        uint32_t sum = 2166136261u;
        for (DWORD i = 0; i < artSize; i++) sum = (sum ^ static_cast<uint8_t>(art[i])) * 16777619u;
        swprintf_s(art_, L"%s\\art_%08x.png", dir_, sum);
        int n = snprintf(head, sizeof(head), "local ART, PICTURE = \"%ls/art_%08x.png\", \"art_%08x\"\n", name, sum, sum);
        const char* more = nullptr;
        DWORD moreSize = 0;
        if (moreId && resource(moreId, more, moreSize)) {  // a second picture, by the same rule
            uint32_t m = 2166136261u;
            for (DWORD i = 0; i < moreSize; i++) m = (m ^ static_cast<uint8_t>(more[i])) * 16777619u;
            swprintf_s(more_, L"%s\\more_%08x.png", dir_, m);
            if (put(more_, "", more, moreSize))
                snprintf(head + n, sizeof(head) - n, "local MORE, MOREPICTURE = \"%ls/more_%08x.png\", \"more_%08x\"\n", name, m, m);
            else more_[0] = 0;
        }
        if (moreId && !more_[0]) snprintf(head + n, sizeof(head) - n, "local MORE, MOREPICTURE = nil, nil\n");
    }
#ifdef VGB_EDITOR
    // Test builds: while the camera editor holds its tools (Ctrl, or X on a controller), the menu does not listen.
    static char more_head[900];
    snprintf(more_head, sizeof(more_head), "%sdo local ok, K = pcall(require, \"ui_kit\") if ok then local I, hold = K.input, false local was = I.pressed "
             "vise.events.on(\"vicegarage.shop.hold\", function(p: any) hold = type(p) == \"table\" and p.on == true end) "
             "I.pressed = function(a: string): boolean return not hold and was(a) end end end\n", head);
#else
    const char* more_head = head;
#endif
    if (found && put(art_, "", art, artSize) && put(script_, more_head, script, scriptSize)) return true;
    game::logf("%ls could not be written to VISE's scripts folder", name);
    return false;
}
void ScriptFile::remove() {
    if (more_[0]) DeleteFileW(more_);
    if (script_[0] && art_[0]) DeleteFileW(script_), DeleteFileW(art_), RemoveDirectoryW(dir_);
}

vise_str_view_t view(const char* s) { return {s, strlen(s)}; }
void emit(const char* name, const char* json) {
    const vise_host_api_v1* a = host::api();
    if (a && a->emit_event) a->emit_event(a->ctx, view(name), view(json), 0);
}
