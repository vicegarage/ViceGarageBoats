// What a delivery by road is about: the boat, the trailer it goes on, and where the truck stops. No game calls here.
#pragma once
#include <cstdint>

#include "road_rules.h"
#include "stands.h"

namespace haul {
struct Job {
    uint64_t model = 0;
    uint32_t look = 0;
    const stands::Hitch* hitch = nullptr;
    road::Rig rig;
    road::Plan plan;
};
// Another boat is ordered: where(rig) looks for a place for it. False: it can't come, and the one that waits stays as it is.
template <class Where> bool take(Job& now, uint64_t model, uint32_t look, const float* sterns, Where where) {
    Job next;
    next.model = model, next.look = look, next.hitch = stands::hitchOf(model);
    if (!next.hitch) return false;
    next.rig = road::rigFor(next.hitch->trailer, sterns[next.hitch->trailer]);
    next.plan = where(next.rig);
    if (!next.plan.found) return false;
    now = next;
    return true;
}
}  // namespace haul
