// The boats' section in the family's menu (family.h): the fee for registering, and fuel. Prices and free marinas are in ViceGarageBoats.ini (settings.h).
#pragma once
#include <cstdint>
#include <vector>

#include "lost_texts.h"

namespace menu {
void join(const char* version);
// From the script: how each marina is now, and whether the player asked for it. One asked for is handed out by the caller.
// Whether the ini hands that marina out and it has not been done since the save was loaded.
bool wanted(int marina);
bool isDone(int marina);  // dealt with since the load
void done(int marina);
// Boats and marinas a save lost: two rows on top. asked: what the player chose, once. bringing: it is being done.
enum class What { none, bring, forget, earlier };
struct Ask { What what = What::none; uint32_t when = 0; };  // when: of the list that was chosen
void missing(const lost_texts::Count&, bool bringing);
Ask asked();
// Lists from the file that have boats or marinas this save does not, a row each below all others: only where the save can't keep its own list.
struct Earlier { uint32_t when = 0; std::string state; lost_texts::Count missing; };
constexpr int kMostEarlier = 4;
void earlier(const std::vector<Earlier>&);
void forget();  // another save is loaded
}  // namespace menu
