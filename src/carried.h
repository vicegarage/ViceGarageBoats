// Puts the scuba gear on the boats that have it, as an object fixed to the boat, and takes it away with it.
#pragma once
#include "carried_rules.h"
#include "game_calls.h"

// Script fiber only, all of these.
namespace carried {

bool offered(uint32_t boat, Gear g);  // that boat has a place for it
const char* spotName(const calls::Handle& boat, Gear g, int spot);  // what the shop calls that place on that boat; null: it has no such place
int roomFor(Gear g, int spot);  // that spot of the boat in the shop, or the first one with room when something stands there now; the same when there is none
const char* whyNot(Gear g, int spot);  // on the boat in the shop, with what is on it now: null, or why it would not be seen
const sight::Focus* focus(Gear g, int spot);  // where it is on the boat in the shop, with what is on that now; null: nowhere
void tryOn(const calls::Handle& boat, int scuba);  // the boat in the shop: this is shown whatever was bought for it, at that spot, -1 not at all. A null handle: no longer
void copy(const calls::Handle& boat, uint32_t look);  // a copy of that boat for its picture: it gets the same, until it is gone
bool whole(const calls::Handle& boat);  // all it should have is on it
void frame(const calls::Handle& ped);
void stop();    // all of it goes away
void saveLoaded();  // the game takes it away with everything else; what is left of it goes at the next frame

}  // namespace carried
