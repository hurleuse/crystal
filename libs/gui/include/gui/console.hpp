#pragma once

#include <imgui.h>

#include "gui/input.hpp"

namespace crystal::gui {
    // A prompt that drops down from the top of the screen and, opened with Shift held, the log (core/log.hpp) under
    // it. It remembers what was entered, and completes the first word of a line to the names the mod offers.
    class Console {
    public:
        // The mod's side of the prompt: what its game can be told.
        struct Commands {
            // The names a word could be the start or a part of, best first. Asked when the word changes.
            std::function<std::vector<std::string>(std::string_view word)> matching;

            // What is shown beside a name that is offered: its value first, then whatever else is worth knowing.
            std::function<std::vector<std::string>(std::string_view name)> described;

            // A line that was entered.
            std::function<void(std::string_view line)> run;
        };

        explicit Console(Commands commands, input::Key toggle = ImGuiKey_GraveAccent);
        Console(const Console&) = delete;
        Console& operator=(const Console&) = delete;
        ~Console();

        // Takes this frame's input and draws the console when it is open.
        void frame();

    private:
        struct State;

        std::unique_ptr<State> state_;
    };
}
