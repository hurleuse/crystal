#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "game/game.hpp"
#include "game/markup.hpp"

namespace crystal::localize {
    [[nodiscard]] inline std::optional<std::string_view> translated(const char* const reference) {
        const char* const text = game::seh_string_ed_get_string(reference);

        return text != nullptr ? std::optional<std::string_view>{text} : std::nullopt;
    }

    [[nodiscard]] inline std::string_view text(const char* const reference) {
        return translated(reference).value_or(reference);
    }

    [[nodiscard]] inline std::optional<std::string> displayed(const std::string_view line) {
        auto shown = markup::stripped(line);

        return shown.find_first_not_of(' ') != std::string::npos ? std::optional{std::move(shown)} : std::nullopt;
    }

    [[nodiscard]] inline std::string label(const char* const reference) {
        return displayed(text(reference)).value_or("Default");
    }
}
