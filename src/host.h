// The loader's side of the mod: VISE (https://github.com/letilav0/VISE), which starts the mod through vise_plugin_init and hands
// it a table of calls. Everything the mod asks of VISE goes through here.
#pragma once
#include <cstdint>
#include <initializer_list>

struct vise_host_api_v1;

namespace host {
// From vise_plugin_init. Null when this VISE will do, otherwise why it won't.
const char* take(const vise_host_api_v1* api);
// From vise_plugin_shutdown: after it nothing here calls VISE any more.
void drop();
bool taken();
const vise_host_api_v1* api();  // null once dropped

uint8_t* gameBase();
uint32_t gameBuild();  // the time stamp in the game image's header

void log(const char* line);
// The game's own hint box, or its subtitle line where VISE has no hint box. Script fiber only.
void subtitle(const char* text);  // one line at the bottom of the screen, without stopping the player; a text marked EN is translated here
void notify(const char* text);

// Script fiber only. What comes back is one value; a handle is two, and second gets its other half.
uint64_t native(uint64_t id, std::initializer_list<uint64_t> args, uint64_t* second = nullptr);
uint64_t nativeN(uint64_t id, const uint64_t* args, int count, uint64_t* second = nullptr);
void wait(unsigned ms);
bool script(void (*f)());

// Puts ours in front of the game function at rva; was gets the way to call the game's own. Null when it is in, otherwise why not.
const char* hook(uint32_t rva, void* ours, void** was);
// VISE lets one mod hook a function. When another has it already, ours goes in front of that one, and calling on reaches it.
bool hookedBy(uint32_t rva, const wchar_t* mod);  // whether the hook in front is that mod's: how its file's name starts, as VISE runs a copy
bool linkable(uint32_t rva);  // whether another mod's hook is there that ours can go in front of
void unhook();  // all of ours, the last one first
void unlink();  // only those in front of another mod's: VISE takes out the others itself
}  // namespace host
