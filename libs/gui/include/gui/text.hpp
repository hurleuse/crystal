#pragma once

#include <functional>
#include <imgui.h>
#include <optional>
#include <string_view>

namespace crystal::gui {
    // A stretch of a line drawn in one colour: its own, or the one the line is drawn in.
    struct Run {
        std::optional<ImVec4> color;
        std::string_view text;
    };

    // Splits a line into the runs to draw. A mod whose game marks its text up, with colour codes or control
    // characters, gives its own to the context, and the game's strings are drawn the way the game shows them.
    using Markup = void (*)(std::string_view line, std::function_ref<void(Run)> emit);

    void unmarked(std::string_view line, std::function_ref<void(Run)> emit);
}
