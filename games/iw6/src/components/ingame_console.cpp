#include "game/command.hpp"
#include "game/dvar.hpp"
#include "gui/console.hpp"

namespace crystal {
    namespace {
        [[nodiscard]] std::vector<std::string> matching(const std::string_view word) {
            std::vector<std::string_view> names{std::from_range, dvar::all() | std::views::transform(&game::Dvar::name)};
            names.append_range(command::all() | std::views::transform(&game::CmdFunction::name));

            std::erase_if(names, [word](const std::string_view name) {
                return not icontains(name, word);
            });

            std::ranges::sort(names, {}, [word](const std::string_view name) {
                return std::pair{not istarts_with(name, word), name};
            });

            return names | std::ranges::to<std::vector<std::string>>();
        }

        [[nodiscard]] std::vector<std::string> described(const std::string_view name) {
            const auto* const dvar = game::dvar_find_var(std::string{name}.c_str());

            if (dvar == nullptr) {
                return {};
            }

            const auto [value, reset, domain] = dvar::description(*dvar);

            return {value, formatted("default {}", reset), domain};
        }

        void run(const std::string_view line) {
            const std::string text{line};

            if (const auto* const dvar = game::dvar_find_var(text.c_str())) {
                const auto [value, reset, domain] = dvar::description(*dvar);
                log::info("{} is \"{}\", default \"{}\", {}", dvar->name, value, reset, domain);
            } else {
                command::execute(text);
            }
        }

        gui::Console console{{
            .matching = matching,
            .described = described,
            .run = run,
        }};

        struct IngameConsole : Component<IngameConsole> {
            static void draw() {
                console.frame();
            }
        };
    }
}
