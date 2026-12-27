// Two signs at each boat shop: one on the building and one at the water's edge, for players coming by boat (the user, 2026-12-22).
#pragma once

namespace signs {

// Writes the models and the picture where VISE's vise-vfs and vise-textures look for them. Before those two start, so that they are there in the
// same start. False, and said in the log, when there can be no signs.
bool start();
bool wrapThere();               // the truck's wrap (wrap.h) is written too, and VISE serves its picture
void frame(float x, float y);  // where the player is: the signs of a shop near there stand, the others don't. Script fiber only
void saveLoaded();
void away();                   // all of them. Script fiber only

}  // namespace signs
