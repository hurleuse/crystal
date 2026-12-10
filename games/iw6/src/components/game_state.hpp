#pragma once

#include <vector>

#include "game/structs/server.hpp"
#include "gui/menu/rows.hpp"

// The match as it stands, kept for its map and put back: what the player holds and has placed, the weapons lying
// around, and the glass and destructibles that are broken. Each tells the player how it went with a toast.
namespace crystal::game_state {
    void save(game::Gentity& player);
    void load(game::Gentity& player);

    [[nodiscard]] std::vector<gui::menu::Row> rows();
}
