#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <inplace_vector>
#include <mutex>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "components/binds.hpp"
#include "components/menu.hpp"
#include "core/log.hpp"
#include "core/ranges.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "game/command.hpp"
#include "game/game.hpp"
#include "game/keys.hpp"
#include "game/player.hpp"
#include "game/structs/client.hpp"
#include "game/structs/shared.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        constexpr auto first_text = static_cast<std::int32_t>(game::bind_command_count);
        constexpr auto name_size = 128;
        constexpr auto shown_keys = 2;

        std::array<std::string, keys::count> texts{};
        std::array<std::string, keys::count> releases{};

        [[nodiscard]] bool is_text(const std::int32_t binding) {
            return binding >= first_text;
        }

        [[nodiscard]] const std::string& text_of(const std::int32_t binding) {
            return texts[static_cast<std::size_t>(binding - first_text)];
        }

        [[nodiscard]] std::string_view binding(const game::KeyNum key) {
            return game::key_get_binding_command(keys::local_client, game::key_get_binding(keys::local_client, key));
        }

        [[nodiscard]] std::inplace_vector<game::KeyNum, shown_keys> further_keys(
            const std::int32_t client,
            const std::string_view command,
            const std::int32_t shown,
            const bool gamepad_only = false
        ) {
            std::inplace_vector<game::KeyNum, shown_keys> found{};

            if (shown >= shown_keys) {
                return found;
            }

            const auto limit = std::min(static_cast<std::size_t>(shown_keys - std::max(shown, 0)), found.capacity());
            const std::scoped_lock _{keys::bindings_lock};

            for (const auto key : keys::all()) {
                const auto current = game::key_get_binding(client, key);

                if (
                    is_text(current)
                    and iequals(trimmed(command::first(text_of(current))), command)
                    and (not gamepad_only or keys::is_gamepad(key))
                ) {
                    found.push_back(key);

                    if (found.size() == limit) {
                        break;
                    }
                }
            }

            return found;
        }

        void bind(const game::KeyNum key, std::string text) {
            const std::scoped_lock _{keys::bindings_lock};
            const auto stock = game::key_get_binding_for_cmd(text.c_str());
            const auto own = stock == 0 and not text.empty();

            if (command::stock_config and (own or is_text(game::key_get_binding(keys::local_client, key)))) {
                return;
            }

            texts[keys::slot(key)] = std::move(text);
            game::key_set_binding(keys::local_client, key, own ? first_text + std::to_underlying(key) : stock);
        }

        [[nodiscard]] bool accepting() {
            const auto& ui = *game::client_ui_active.get();

            return ui.connection_state != game::Connstate::disconnected
                and std::ranges::none_of(reflect::enumerators<game::KeyCatcher>, [&ui](const game::KeyCatcher catcher) {
                    return (ui.key_catchers & std::to_underlying(catcher)) != 0;
                });
        }

        [[nodiscard]] gui::menu::Row button_row(const binds::Bind& entry) {
            return {
                titled(entry.name),
                gui::menu::choice(gui::menu::Bound<std::optional<Settings::Button>>{
                    .get = [name = entry.name] {
                        return std::optional<Settings::Button>{lookup(*settings<Settings::Buttons>(), name)};
                    },
                    .set = [name = entry.name](const std::optional<Settings::Button> button) {
                        edit_settings([&](Settings::Buttons& buttons) {
                            buttons.erase(name);

                            if (button) {
                                buttons.emplace(name, *button);
                            }
                        });
                    },
                }),
            };
        }

        struct Binds : Component<Binds> {
            struct Hooks {
                static void key_bind_f() {
                    const auto args = command::arguments(*game::cmd_args.get());
                    const auto key = args.size() < 2uz ? std::nullopt : keys::parse(args[1]);

                    if (not key) {
                        log::warn("usage: bind <key> [command]");
                    } else if (args.size() > 2uz) {
                        bind(*key, args.subspan(2uz) | joined(" "));
                    } else if (const auto text = binding(*key); text.empty()) {
                        log::info("{} is not bound", keys::name(*key));
                    } else {
                        log::info("{} \"{}\"", keys::name(*key), text);
                    }
                }

                static void key_unbind_f() {
                    const auto args = command::arguments(*game::cmd_args.get());
                    const auto key = args.size() == 2uz ? keys::parse(args[1]) : std::nullopt;

                    if (key) {
                        bind(*key, {});
                    } else {
                        log::warn("usage: unbind <key>");
                    }
                }

                static void key_unbindall_f() {
                    for (const auto key : keys::all()) {
                        bind(key, {});
                    }
                }

                static void key_write_bindings(const std::int32_t client, const std::int64_t file) {
                    const auto lines = keys::all()
                        | std::views::filter([client](const game::KeyNum key) {
                            const auto current = game::key_get_binding(client, key);

                            return is_text(current) or (current != 0 and not keys::is_gamepad(key));
                        })
                        | std::views::transform([](const game::KeyNum key) {
                            return formatted("bind {} \"{}\"\n", keys::name(key), binding(key));
                        })
                        | std::views::join
                        | std::ranges::to<std::string>();

                    game::fs_write(lines.data(), lines.size(), file);
                }

                static void cl_exec_binding(const auto next, auto, const std::int32_t current, auto...) {
                    if (not is_text(current)) {
                        next();
                    }
                }

                static const char* key_get_binding_command(const auto next, auto, const std::int32_t current) {
                    return is_text(current) ? text_of(current).c_str() : next();
                }

                static std::int32_t key_get_command_assignment(
                    const auto next,
                    const std::int32_t client,
                    const char* const command,
                    game::KeyNum* const found
                ) {
                    auto count = next();

                    for (const auto key : further_keys(client, command, count)) {
                        found[count++] = key;
                    }

                    return count;
                }

                static std::int32_t cl_get_key_binding_internal(
                    const auto next,
                    const std::int32_t client,
                    const char* const command,
                    char* const names,
                    const std::int32_t gamepad
                ) {
                    auto count = next();

                    for (const auto key : further_keys(client, command, count, gamepad == 1)) {
                        game::key_keynum_to_string_buf(key, names + name_size * count++, name_size, gamepad);
                    }

                    return count;
                }
            };

            struct Commands {
                static void bindlist(const command::Console call) {
                    command::list(
                        keys::all()
                            | std::views::filter([](const game::KeyNum key) {
                                return not binding(key).empty();
                            })
                            | std::views::transform([](const game::KeyNum key) {
                                return formatted("{} \"{}\"", keys::name(key), binding(key));
                            }),
                        call.args
                    );
                }
            };

            struct Fallbacks {
                static bool execute_binding(const command::Console call) {
                    const auto names = std::span{*game::bind_commands.get()}.first(game::cl_executed_bindings);

                    for (const auto [index, name] : std::views::enumerate(names) | std::views::drop(1)) {
                        const std::string_view phrase{name};
                        const auto words = static_cast<std::size_t>(std::ranges::count(phrase, ' ')) + 1uz;

                        const auto matches = words <= call.args.size()
                            and std::ranges::equal(
                                call.args.first(words),
                                phrase | std::views::split(' '),
                                [](const char* const argument, const auto part) {
                                    return iequals(argument, std::string_view{part});
                                }
                            );

                        if (matches) {
                            const auto rest = call.args.subspan(words);
                            const auto key = rest.empty() ? std::nullopt : from_decimal<std::int32_t>(rest.front());
                            game::cl_exec_binding(
                                keys::local_client,
                                static_cast<std::int32_t>(index),
                                key.value_or(-1),
                                name[0] == '-' ? 1 : 0
                            );

                            return true;
                        }
                    }

                    return false;
                }

                static bool execute_bind(const command::Console call) {
                    const std::string_view word{call.args.front()};

                    const auto found = binds::all | find_if([word](const binds::Bind& entry) {
                        return word.starts_with('+') and iequals(word.substr(1uz), entry.name);
                    });

                    if (found) {
                        found->run();
                    }

                    return found.has_value();
                }
            };

            struct Keys {
                static bool observe(const keys::Event event) {
                    const auto& [client, key, down] = event;
                    const auto slot = keys::slot(key);

                    if (not down) {
                        if (auto release = std::exchange(releases[slot], {}); not release.empty()) {
                            command::execute(std::move(release));
                        }

                        return false;
                    }

                    const auto current = game::key_get_binding(client, key);

                    if (not is_text(current) or game::key_is_down(client, key) != 0 or not accepting()) {
                        return false;
                    }

                    const auto& text = text_of(current);

                    if (text.starts_with('+')) {
                        command::execute(formatted("{} {}", text, slot));
                        releases[slot] = formatted("-{} {}", std::string_view{text}.substr(1uz), slot);
                    } else {
                        command::execute(text);
                    }

                    return false;
                }

                static bool trigger(const keys::Event event) {
                    const auto& [_, key, down] = event;

                    if (not down or not accepting()) {
                        return false;
                    }

                    const auto& [buttons] = settings<Settings::Buttons>();
                    const auto crouched = player::crouched(game::cg.get()->predicted_player_state);
                    const Settings::Button pressed{std::to_underlying(key)};

                    auto triggered = false;

                    for (const auto& entry : binds::all) {
                        if (lookup(buttons, entry.name) == pressed and (crouched or not entry.crouched)) {
                            entry.run();
                            triggered = true;
                        }
                    }

                    return triggered;
                }
            };

            struct Menu {
                static std::vector<gui::menu::Row> binds() {
                    auto rows = binds::all
                        | std::views::filter([](const binds::Bind& entry) {
                            return entry.options != nullptr;
                        })
                        | std::views::transform([](const binds::Bind& entry) {
                            return gui::menu::submenu(titled(entry.name), entry.options);
                        })
                        | std::ranges::to<std::vector>();

                    rows.append_range(binds::all | std::views::transform(button_row));

                    return rows;
                }
            };
        };
    }
}
