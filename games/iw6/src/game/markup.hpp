#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

#include "core/ranges.hpp"

// The engine's text: ^0 to ^9 switch colour, ^\x01 and ^\x02 start an icon, and other control characters are not shown.
namespace crystal::markup {
    inline constexpr auto escape = '^';
    inline constexpr auto icon_header = 5uz;

    [[nodiscard]] constexpr std::optional<std::size_t> color_code(const std::string_view sequence) {
        const auto colored = sequence.size() >= 2uz and sequence[0] == escape and between(sequence[1], '0', '9');

        return colored ? std::optional{static_cast<std::size_t>(sequence[1] - '0')} : std::nullopt;
    }

    [[nodiscard]] constexpr bool hidden_control(const char character) {
        return static_cast<unsigned char>(character) < 0x20u and not one_of(character, '\t', '\n', '\r');
    }

    [[nodiscard]] constexpr std::string visible(const std::string_view text) {
        return text | std::views::filter(std::not_fn(hidden_control)) | std::ranges::to<std::string>();
    }

    [[nodiscard]] constexpr std::size_t control_size(const std::string_view sequence) {
        if (sequence.front() != escape) {
            return hidden_control(sequence.front()) ? 1uz : 0uz;
        }

        if (color_code(sequence)) {
            return 2uz;
        }

        const auto icon = sequence.size() >= icon_header and one_of(sequence[1], '\x01', '\x02');

        return icon ? std::min(sequence.size(), icon_header + static_cast<std::uint8_t>(sequence[4])) : 0uz;
    }

    struct Run {
        std::optional<std::size_t> color;
        std::string_view text;

        [[nodiscard]] constexpr bool operator==(const Run&) const = default;
    };

    template<typename Emit>
    constexpr void for_each_run(const std::string_view line, Emit&& emit) {
        std::optional<std::size_t> color{};
        auto start = 0uz;

        for (auto offset = 0uz; offset <= line.size();) {
            const auto sequence = line.substr(offset);
            const auto size = sequence.empty() ? 1uz : control_size(sequence);

            if (size == 0uz) {
                ++offset;
                continue;
            }

            if (offset > start) {
                emit(Run{
                    .color = color,
                    .text = line.substr(start, offset - start),
                });
            }

            color = color_code(sequence).or_else([color] {
                return color;
            });
            offset += size;
            start = offset;
        }
    }

    [[nodiscard]] constexpr std::vector<Run> runs(const std::string_view line) {
        std::vector<Run> found{};

        for_each_run(line, [&found](const Run run) {
            found.push_back(run);
        });

        return found;
    }

    [[nodiscard]] constexpr std::string stripped(const std::string_view line) {
        std::string plain{};
        plain.reserve(line.size());

        for_each_run(line, [&plain](const Run run) {
            plain.append(run.text);
        });

        return plain;
    }

    static_assert(control_size("^\x01\x20\x20\x03" "abc") == 8uz and control_size("^ ") == 0uz);
    static_assert(runs("a^1b^ c") == std::vector<Run>{
        {
            .color = {},
            .text = "a",
        },
        {
            .color = 1uz,
            .text = "b^ c",
        },
    });
    static_assert(runs("^2").empty() and runs("^1^2hi") == std::vector<Run>{
        {
            .color = 2uz,
            .text = "hi",
        },
    });
    static_assert(stripped("^3Gold^7") == "Gold" and stripped("\x14Slot\x15") == "Slot");
}
