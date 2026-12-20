// The boats' section in the family's menu (family.h): the marinas, each with its price, the fee for registering, and fuel.
#pragma once

namespace menu {
enum class State { unknown, notYet, forSale, owned };
void join(const char* version);
// From the script: how each marina is now, and whether the player asked for it. One asked for is handed out by the caller.
void set(int marina, State);
bool wanted(int marina);
void done(int marina);
void forget();  // another save is loaded
}  // namespace menu
