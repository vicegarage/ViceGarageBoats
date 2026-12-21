// The mod's scripts for VISE's Luau, which it carries in itself: written into VISE's scripts folder at the start and taken away at the end.
#pragma once
#include <windows.h>

#include "vise.h"

struct ScriptFile {
    // name: NAME.luau, and the folder NAME for its picture. The script gets the picture's path as ART. False, and said in the log, when it can't be.
    bool write(int script, int art, const wchar_t* name);
    void remove();

private:
    wchar_t script_[MAX_PATH] = L"", art_[MAX_PATH] = L"", dir_[MAX_PATH] = L"";
};
// The events the scripts and the mod talk over.
vise_str_view_t view(const char* s);
void emit(const char* name, const char* json);
