#pragma once

#include <functional>
#include <string_view>
#include <utility>

#include "gui/input.hpp"
#include "gui/null/backend.hpp"
#include "gui/overlay.hpp"

namespace crystal::tested {
    // A context and a null backend, with frames and key presses on demand.
    struct Stage {
        gui::Context context;
        gui::null::Backend backend;
        std::function<void()> paint;

        Stage(
            std::function<void()> painted,
            const gui::Capabilities capabilities = {.effects = true},
            const gui::Markup markup = gui::unmarked
        ) : context{markup}, backend{capabilities}, paint{std::move(painted)} {}

        void frame() {
            const gui::Frame shown{
                .size = {1920.0f, 1080.0f},
                .cursor = {},
                .focused = true,
                .step = 1.0f / 60.0f,
            };

            context.present(backend, shown, paint);
        }

        void set(const gui::input::Key key, const bool down) {
            gui::input::post_key(key, down);
            frame();
        }

        void press(const gui::input::Key key) {
            set(key, true);
            set(key, false);
        }

        void type(const std::string_view text) {
            for (const auto character : text) {
                gui::input::post_character(static_cast<wchar_t>(character));
                frame();
            }
        }
    };
}
