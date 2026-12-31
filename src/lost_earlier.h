// What the last lists in the file (look_file.h) could bring back, for where the save has none of its own: Tequila's native mode, or a damaged one. No calls of the
// game, of VISE or of Windows here.
#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "look_file.h"
#include "lost_rules.h"

namespace lost_earlier {

struct Offer {
    uint32_t when = 0;  // of the list
    uint64_t dollars = 0;
    lost::List list;      // what the save does not have is missing
    uint8_t marinas = 0;  // a bit for each it does not have
};
// numbers: of all vehicles the game has anywhere; since: this play, whose own list is none. Newest first; of lists that would bring back the same, the newest one.
inline std::vector<Offer> offers(const std::vector<looks::Kept>& all, const std::vector<uint32_t>& numbers, uint8_t owned, int homes, uint32_t since, bool anyStory = true) {
    std::vector<Offer> out;
    std::vector<std::pair<std::vector<uint32_t>, uint8_t>> had;
    for (const looks::Kept& k : all) {
        Offer o;
        if (k.since == since || lost::unpack(k.list.data(), k.list.size(), o.list) != lost::Got::good || homes < o.list.homes) continue;  // not boats of a later time
        if (!anyStory && !lost::mayOffer(o.list, homes, numbers)) continue;
        o.when = k.when, o.dollars = k.dollars, o.marinas = static_cast<uint8_t>(o.list.owned & ~owned);
        for (lost::Thing& t : o.list.things) t.missing = false;
        std::vector<uint32_t> gone;
        for (const int i : lost::missing(o.list, numbers)) o.list.things[i].missing = true, gone.push_back(o.list.things[i].number);
        if (gone.empty() && !o.marinas) continue;
        std::sort(gone.begin(), gone.end());
        std::pair<std::vector<uint32_t>, uint8_t> what{std::move(gone), o.marinas};
        if (std::find(had.begin(), had.end(), what) != had.end()) continue;
        had.push_back(std::move(what)), out.push_back(std::move(o));
    }
    return out;
}
// Whether the vehicles there are now belong to the story of that list. A new game from the pause menu reads no save, so nobody says that this is another one.
inline bool sameStory(const std::string& packed, const std::vector<uint32_t>& numbers) {
    lost::List l;
    if (lost::unpack(packed.data(), packed.size(), l) != lost::Got::good) return true;
    std::vector<uint32_t> own = l.witnesses;
    for (const lost::Thing& t : l.things)
        if (!t.missing) own.push_back(t.number);
    own.erase(std::remove_if(own.begin(), own.end(), lost::everyStory), own.end());
    return own.empty() || std::any_of(own.begin(), own.end(), [&](uint32_t n) { return std::find(numbers.begin(), numbers.end(), n) != numbers.end(); });
}

}  // namespace lost_earlier
