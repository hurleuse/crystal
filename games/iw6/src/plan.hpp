#pragma once

#include <array>

#include "component/component.hpp"
#include "game/game.hpp"
#include "loader/loader.hpp"
#include "memory/hook.hpp"

namespace crystal {
    // When the mod's components act.
    enum class Stage {
        // In main, before the game's executable is loaded.
        post_start,
        // Once the game has unpacked its code, on its main thread, before any of that code has run.
        post_unpack,
        // Each frame, with the frame drawn and the overlay open for painting.
        draw,
        // Each frame of the game's main thread.
        main_frame,
        // Each frame of the server, where entity and script calls are legal.
        server_frame,
    };

    inline loader::Imports imports{};

    namespace facets {
        struct Imports {
            template<typename Replacements>
            static void install() {
                imports.replace_all<Replacements>();
            }
        };

        using Hooks = memory::Detours<^^game>;
    }

    // Imports and Hooks are above; each other facet is defined by the header of what it fills.
    struct Plan {
        using Stage = crystal::Stage;

        static constexpr auto facets = ^^crystal::facets;

        static constexpr auto order = std::to_array<component::Facet<Stage>>({
            {
                .name = "Imports",
                .installed = Stage::post_start,
            },
            {
                .name = "Hooks",
                .installed = Stage::post_unpack,
            },
            {
                .name = "Dvars",
                .installed = Stage::post_unpack,
            },
            {
                .name = "Assets",
                .installed = Stage::post_unpack,
            },
            {
                .name = "Commands",
                .installed = Stage::post_unpack,
            },
            {
                .name = "Fallbacks",
                .installed = Stage::post_unpack,
            },
            {
                .name = "Keys",
                .installed = Stage::post_unpack,
            },
            {
                .name = "Builtins",
                .installed = Stage::post_unpack,
            },
            {
                .name = "Binds",
                .installed = Stage::post_unpack,
            },
            {
                .name = "Menu",
                .installed = Stage::post_unpack,
            },
        });
    };

    template<typename T>
    using Component = component::Registered<Plan, T>;
}
