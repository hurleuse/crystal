#pragma once

#include <string>
#include <vector>

#include "component/component.hpp"
#include "core/reflect.hpp"
#include "gui/menu/rows.hpp"

namespace crystal::menu {
    enum class Section {
        self,
        aimbot,
        weapons,
        killstreaks,
        binds,
        game_settings,
        menu,
        bots,
        players,
    };

    using Rows = std::vector<gui::menu::Row> (*)();

    inline constexpr auto disconnected = "Disconnected";
    inline reflect::EnumArray<Section, Rows> sections{};

    // A line under the menu for three seconds. From any thread.
    void toast(std::string text);
}

namespace crystal::facets {
    struct Menu : component::KeyedInto<menu::sections> {};
}
