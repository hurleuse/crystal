#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "component/component.hpp"
#include "core/log.hpp"
#include "core/mailbox.hpp"
#include "core/ranges.hpp"
#include "core/text.hpp"
#include "game/game.hpp"
#include "game/structs/server.hpp"

namespace crystal::command {
    using Args = std::span<const char* const>;

    struct Console {
        Args args;
    };

    struct Server : Console {};

    inline std::vector<bool (*)(Console)> fallbacks{};
    inline Mailbox<std::string> pending{};
    inline auto stock_config = false;

    inline void execute(std::string text) {
        pending.post(std::move(text));
    }

    [[nodiscard]] constexpr std::string_view first(const std::string_view text) {
        auto quoted = false;

        for (const auto [index, character] : std::views::enumerate(text)) {
            quoted = quoted != (character == '"');

            if ((character == ';' and not quoted) or one_of(character, '\n', '\r')) {
                return text.substr(0uz, static_cast<std::size_t>(index));
            }
        }

        return text;
    }

    static_assert(first("set a \"b;c\"; d") == "set a \"b;c\"" and first("a\nb") == "a");
    static_assert(first("wait 20") == "wait 20" and first(";").empty());

    [[nodiscard]] inline std::vector<const game::CmdFunction*> all() {
        std::vector<const game::CmdFunction*> found{};

        for (const auto* command = *game::cmd_functions.get(); command != nullptr; command = command->next) {
            found.push_back(command);
        }

        return found;
    }

    [[nodiscard]] inline Args arguments(const game::CmdArgs& args) {
        const auto nesting = static_cast<std::size_t>(args.nesting);

        return {args.argv[nesting], static_cast<std::size_t>(args.argc[nesting])};
    }

    inline void list(std::ranges::input_range auto&& range, const Args args) {
        const auto pattern = args.size() > 1uz ? std::string_view{args[1]} : std::string_view{};

        auto lines = std::forward<decltype(range)>(range)
            | std::views::filter([pattern](const std::string_view line) {
                return pattern.empty() or icontains(line.substr(0uz, line.find(' ')), pattern);
            })
            | std::ranges::to<std::vector<std::string>>();

        std::ranges::sort(lines);
        lines.push_back(formatted("{} listed", lines.size()));

        log::info("{}", lines | joined("\n"));
    }

    template<auto Run>
    void add(const char* const name) {
        constexpr auto server = std::same_as<decltype(Run), void (*)(Server)>;
        static constinit game::CmdFunction node{};

        const auto thunk = +[]() -> void {
            Run({arguments(*(server ? game::sv_cmd_args : game::cmd_args).get())});
        };

        if constexpr (server) {
            static constinit game::CmdFunction forward{};
            game::cmd_add_command_internal(name, game::cbuf_add_server_text_f.get(), &forward);
            game::cmd_add_server_command_internal(name, thunk, &node);
        } else {
            game::cmd_add_command_internal(name, thunk, &node);
        }
    }
}

namespace crystal::facets {
    struct Commands : component::RegisteredBy<^^command::add> {};
    struct Fallbacks : component::AppendedTo<command::fallbacks> {};
}
