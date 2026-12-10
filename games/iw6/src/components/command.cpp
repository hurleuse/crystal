#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/files.hpp"
#include "core/log.hpp"
#include "core/scoped_value.hpp"
#include "core/text.hpp"
#include "game/command.hpp"
#include "game/dvar.hpp"
#include "game/game.hpp"
#include "game/structs/shared.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        struct Script {
            std::string text;
            std::size_t offset{};
            std::int64_t waiting{};
        };

        std::vector<Script> scripts{};
        std::vector<std::string> incoming{};
        auto current = static_cast<Script*>(nullptr);

        [[nodiscard]] std::optional<const char*> only_argument() {
            const auto args = command::arguments(*game::cmd_args.get());

            return args.size() == 2uz ? std::optional{args[1]} : std::nullopt;
        }

        void run(std::string text) {
            if (current == nullptr) {
                command::execute(std::move(text));
            } else {
                current->text = formatted("{}\n{}", text, std::string_view{current->text}.substr(current->offset));
                current->offset = 0uz;
            }
        }

        void restart(const bool load_scripts) {
            if (game::sv_loaded()) {
                game::sv_fast_restart(game::LocalClientNum::client_0);
                *game::sv_load_scripts.get() = load_scripts;
            }
        }

        struct Command : Component<Command> {
            struct Hooks {
                static void cbuf_execute(const auto next, const std::int32_t client, const std::int32_t controller) {
                    next();

                    if (current != nullptr) {
                        return;
                    }

                    command::pending.collect(incoming);

                    for (auto& text : incoming) {
                        scripts.push_back({.text = std::move(text)});
                    }

                    incoming.clear();

                    for (auto& script : scripts) {
                        const ScopedValue _{current, &script};
                        --script.waiting;

                        while (script.offset < script.text.size() and script.waiting <= 0) {
                            const auto line = command::first(std::string_view{script.text}.substr(script.offset));
                            script.offset = std::min(script.offset + line.size() + 1uz, script.text.size());

                            if (line.size() < 1024uz) {
                                std::array<char, 1024uz> buffer{};
                                game::cmd_execute_single_command(client, controller, copy_terminated(buffer, line).c_str());
                            } else {
                                game::cmd_execute_single_command(client, controller, std::string{line}.c_str());
                            }
                        }
                    }

                    std::erase_if(scripts, [](const Script& script) {
                        return script.offset >= script.text.size();
                    });
                }

                static void cbuf_init(const auto next) {
                    next();
                    scripts.clear();
                    command::pending.collect(incoming);
                    incoming.clear();
                }

                static void cmd_com_error_cleanup(const auto next) {
                    next();
                    current = nullptr;
                    command::stock_config = false;
                }

                static void cmd_exec_f(const auto next) {
                    auto text = only_argument().and_then([](const std::string_view name) {
                        std::filesystem::path path{name};

                        return files::read(path.has_extension() ? path : path.replace_extension(".cfg"));
                    });

                    if (text) {
                        return run(std::move(*text));
                    }

                    const ScopedValue _{command::stock_config, true};
                    next();
                }

                static void cmd_execute_whitelisted_command(const auto next) {
                    const ScopedValue _{command::stock_config, false};
                    next();
                }

                static void cmd_wait_f(const auto next) {
                    if (current == nullptr) {
                        return next();
                    }

                    current->waiting = only_argument().and_then(from_decimal<std::int64_t>).value_or(1);
                }

                static void cl_forward_command_to_server(const auto next) {
                    const command::Console call{command::arguments(*game::cmd_args.get())};

                    if (std::ranges::none_of(command::fallbacks, [&](const auto fallback) {
                        return fallback(call);
                    })) {
                        next();
                    }
                }
            };

            struct Commands {
                static void quit(command::Console) {
                    game::com_quit_f();
                }

                static void echo(const command::Console call) {
                    log::info("{}", call.args.subspan(1uz) | joined(" "));
                }

                static void vstr(command::Console) {
                    if (const auto* const dvar = game::dvar_find_var(only_argument().value_or(""))) {
                        run(game::dvar_displayable_value(dvar));
                    }
                }

                static void cmdlist(const command::Console call) {
                    command::list(command::all() | std::views::transform(&game::CmdFunction::name), call.args);
                }

                static void dvarlist(const command::Console call) {
                    command::list(
                        dvar::all() | std::views::transform([](const game::Dvar* const entry) {
                            return formatted("{} \"{}\"", entry->name, game::dvar_displayable_value(entry));
                        }),
                        call.args
                    );
                }

                static void map(const command::Console call) {
                    if (call.args.size() < 2uz or game::sv_map_exists(call.args[1]) == 0) {
                        log::warn("usage: map <installed map> [game type]");

                        return;
                    }

                    if (game::party_are_we_host(game::g_lobby_data.get()) == 0) {
                        dvar::set(dvar::at("xblive_privatematch"), true);
                        game::cl_live_start_private_match_host();
                    }

                    const auto& game_type = dvar::at("ui_gametype");

                    if (call.args.size() > 2uz) {
                        dvar::set(game_type, call.args[2]);
                    }

                    dvar::set(dvar::at("ui_mapname"), call.args[1]);
                    dvar::set(dvar::at("g_gametype"), dvar::get<const char*>(game_type));
                    game::cbuf_add_call(game::LocalClientNum::client_0, game::ui_map.get());
                }

                static void map_restart(command::Server) {
                    restart(true);
                }

                static void fast_restart(command::Server) {
                    restart(false);
                }
            };
        };
    }
}
