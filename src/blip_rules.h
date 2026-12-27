// Icons on the map that are really removed. The game answers "is it there" and removes only for the game script that made the icon, and VISE runs a mod under more than one of
// them: an icon could read as gone, was forgotten and stayed on the map (B-069). Where an icon is can be asked under any script (0, 0, 0: the game has none by that number).
// Game: bool placed(id): it is somewhere; bool mine(id): DOES_BLIP_EXIST; bool remove(id): REMOVE_BLIP, true when the game took it.
#pragma once
#include <cstdint>

namespace blips {

template <class Game> struct Keeper {
    Game game;
    int32_t leaving[16] = {};  // to be removed as soon as the script that made them runs again
    bool there(int32_t id) { return id && (game.placed(id) || game.mine(id)); }
    void remove(int32_t id) {
        if (!id || game.remove(id) || !there(id)) return;
        for (int32_t l : leaving) if (l == id) return;
        for (int32_t& l : leaving) if (!l) return void(l = id);
    }
    void frame() {  // every frame
        for (int32_t& l : leaving) if (l && (game.remove(l) || !there(l))) l = 0;
    }
    void forget() { for (int32_t& l : leaving) l = 0; }  // a save was loaded: the game has dropped them all
};

}  // namespace blips
