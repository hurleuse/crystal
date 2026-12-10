#pragma once

#include "game/structs/shared.hpp"
#include "gui/menu/rows.hpp"

// How the local player's weapons handle: what each weapon, or all of them, is set to do when it is swapped, raised
// and fired.
namespace crystal::weapon_handling {
    // Only the client's prediction and view weapon run on cg's player state, so the server never sees what this decides.
    [[nodiscard]] bool fires_aimed(const game::PlayerState& state);

    // What one weapon is set to do.
    [[nodiscard]] gui::menu::Page page(game::Weapon weapon);
}
