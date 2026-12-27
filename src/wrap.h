// The Boat Hoes wrap on the truck that brings boats by road: thin shells of our own, each fixed to the part of the truck it covers.
#pragma once
#include "game_calls.h"

namespace wrap {

constexpr char kFace[] = "vg_boathoes_wrap_face_199460";  // our picture: its key comes after every key of the game's store, like the signs'
struct Piece { const char* name; const char* bone; float x, y, z; };  // the model's name after "vg_boathoes_wrap_"; the part it moves with, and where that is on the truck
inline constexpr Piece kPieces[] = {
    {"body_lfront", "chassis", 0, 0, 0}, {"body_lrear", "chassis", 0, 0, 0}, {"body_rfront", "chassis", 0, 0, 0}, {"body_rrear", "chassis", 0, 0, 0}, {"body_top", "chassis", 0, 0, 0},  // in five: a model over 64 KB crashes the game
    {"dside_f", "door_dside_f", -1.002f, 1.624f, -.053f}, {"dside_r", "door_dside_r", -.995f, .511f, -.045f},
    {"pside_f", "door_pside_f", 1.002f, 1.624f, -.053f}, {"pside_r", "door_pside_r", .995f, .515f, -.045f},
    {"bonnet", "bonnet", 0, 1.820f, .292f}, {"boot", "boot", 0, -3.186f, -.340f},
};
constexpr int kCount = sizeof(kPieces) / sizeof(kPieces[0]);
constexpr int kResource = 320;  // wrap.rc: the picture, then the models, and their lists 20 further

// Script fiber only, all of these.
void on(const calls::Handle& truck);  // begins to put it on that truck
bool busy();                          // it is still being put on
void frame();                         // goes on with it, and takes it away where the truck is gone
void stop();                          // all of it goes away
void forget();                        // the game has taken it away with everything else

}  // namespace wrap
