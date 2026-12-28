// Which berth each boat that a save lost gets, and which marinas have to be given first. No game calls.
#pragma once
#include <algorithm>
#include <vector>

#include "boats.h"
#include "lost_rules.h"
#include "marinas.h"

namespace lost_plan {

struct Taken { bool at[marinas::kCount][marinas::kBerths] = {}; };  // by slot (marinas::slotOf), as a boat's space on the list
struct Put { int thing, marina, slot; };
struct Plan {
    std::vector<Put> puts;
    uint8_t marinas = 0;  // a bit for each: on the list as the player's, and lost
    int noBerth = 0;      // boats no berth is free for
    int unknown = 0;      // boats this version does not know or keep
};

inline Plan plan(const lost::List& l, const std::vector<int>& missing, uint8_t ownedNow, Taken taken) {
    using sizes::Size;
    Plan p;
    p.marinas = static_cast<uint8_t>(l.owned & ~ownedNow & ((1 << marinas::kCount) - 1));
    const uint8_t owned = ownedNow | p.marinas;
    Size berth[marinas::kCount][marinas::kBerths];  // none: the marina has no such slot
    for (int g = 0; g < marinas::kCount; g++) {
        std::fill(std::begin(berth[g]), std::end(berth[g]), Size::none);
        for (int i = 0; i < marinas::kAll[g].count; i++) berth[g][marinas::slotOf(marinas::kAll[g], i)] = marinas::kAll[g].berths[i].size;
    }
    const auto free = [&](int g, int slot, Size boat) { return (owned >> g & 1) && berth[g][slot] != Size::none && berth[g][slot] >= boat && !taken.at[g][slot]; };
    const auto put = [&](int thing, int g, int slot) { taken.at[g][slot] = true, p.puts.push_back({thing, g, slot}); };
    std::vector<int> looking;
    const auto sizeOf = [&](int thing) {
        const boats::Kind* k = boats::byItem(l.things[thing].model);
        return k && k->keeps ? k->size() : Size::none;
    };
    for (const int i : missing) {
        const lost::Thing& t = l.things[i];
        const Size size = sizeOf(i);
        const int g = marinas::byItem(t.place);
        if (size == Size::none) p.unknown++;
        else if (g >= 0 && t.space >= 0 && t.space < marinas::kBerths && free(g, t.space, size)) put(i, g, t.space);
        else looking.push_back(i);
    }
    std::stable_sort(looking.begin(), looking.end(), [&](int a, int b) { return sizeOf(a) > sizeOf(b); });  // the big ones have the least choice
    for (const int i : looking) {
        const int home = marinas::byItem(l.things[i].place);
        int marina = -1, slot = -1;
        const auto look = [&](int g) {  // the smallest that fits
            for (int s = 0; s < marinas::kBerths; s++)
                if (free(g, s, sizeOf(i)) && (marina < 0 || berth[g][s] < berth[marina][slot])) marina = g, slot = s;
        };
        if (home >= 0) look(home);
        for (int g = 0; g < marinas::kCount && (home < 0 || marina != home); g++) look(g);
        if (marina < 0) p.noBerth++;
        else put(i, marina, slot);
    }
    std::sort(p.puts.begin(), p.puts.end(), [](const Put& a, const Put& b) { return a.thing < b.thing; });
    return p;
}

}  // namespace lost_plan
