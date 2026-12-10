#include <ranges>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "components/menu.hpp"
#include "game/game.hpp"
#include "game/gsc.hpp"
#include "game/killstreak.hpp"
#include "game/player.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        struct Killstreaks : Component<Killstreaks> {
            struct Builtins {
                static Settings::Killstreaks killstreak_settings() {
                    return *settings<Settings::Killstreaks>();
                }
            };

            struct Menu {
                static std::vector<gui::menu::Row> killstreaks() {
                    auto use_waiter = setting_row<^^Settings::Killstreaks::disable_use_waiter>();
                    auto& state = std::get<gui::menu::Toggle>(use_waiter.control).state;

                    state.set = [set = std::move(state.set)](const bool disabled) {
                        set(disabled);

                        if (game::sv_loaded()) {
                            gsc::post([] {
                                gsc::call(gsc::level, "killstreaks::apply_use_waiters");
                            });
                        }
                    };

                    std::vector<gui::menu::Row> all{};
                    all.emplace_back("Fill Streaks", gui::menu::Action{.run = [] {
                        player::call(player::local(), "killstreaks::fill_killstreaks");
                    }});
                    all.push_back(std::move(use_waiter));

                    for (const auto& package : killstreak::packages) {
                        all.push_back(gui::menu::submenu(package.title, [&package] {
                            return package.streaks
                                | std::views::transform([](const std::string_view streak) {
                                    return gui::menu::Row{
                                        killstreak::label(streak),
                                        gui::menu::Action{[streak] {
                                            player::call(player::local(), "killstreaks::give_killstreak", streak);
                                        }},
                                    };
                                })
                                | std::ranges::to<std::vector>();
                        }));
                    }

                    return all;
                }
            };
        };
    }
}
