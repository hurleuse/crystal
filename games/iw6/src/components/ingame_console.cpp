#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <imgui.h>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/cstring_view.hpp"
#include "core/log.hpp"
#include "core/ranges.hpp"
#include "core/text.hpp"
#include "game/command.hpp"
#include "game/dvar.hpp"
#include "game/game.hpp"
#include "game/keys.hpp"
#include "game/level.hpp"
#include "gui/console.hpp"
#include "mod.hpp"
#include "plan.hpp"
#include "tasks.hpp"

namespace crystal {
    namespace {
        struct ColorDvars {
            const game::Dvar* input_box{};
            const game::Dvar* input_hint_box{};
            const game::Dvar* output_bar{};
            const game::Dvar* output_slider{};
            const game::Dvar* output_window{};
            const game::Dvar* dvar_match{};
            const game::Dvar* dvar_value{};
            const game::Dvar* dvar_inactive_value{};
            const game::Dvar* cmd_match{};
            const game::Dvar* ghost{};
            const game::Dvar* selected{};
        };

        ColorDvars color_dvars{};
        std::atomic arenas_requested{false};

        [[nodiscard]] ImVec4 color_of(const game::Dvar* const dvar, const ImVec4 fallback) {
            if (dvar == nullptr or dvar->type != game::DvarType::vec4) {
                return fallback;
            }

            const auto& [r, g, b, a] = dvar->current.vec4;

            return {r, g, b, a};
        }

        [[nodiscard]] gui::Console::Colors console_colors() {
            constexpr gui::Console::Colors defaults{};

            return {
                .input_box = color_of(color_dvars.input_box, defaults.input_box),
                .input_hint_box = color_of(color_dvars.input_hint_box, defaults.input_hint_box),
                .output_bar = color_of(color_dvars.output_bar, defaults.output_bar),
                .output_slider = color_of(color_dvars.output_slider, defaults.output_slider),
                .output_window = color_of(color_dvars.output_window, defaults.output_window),
                .dvar_match = color_of(color_dvars.dvar_match, defaults.dvar_match),
                .dvar_value = color_of(color_dvars.dvar_value, defaults.dvar_value),
                .dvar_inactive_value = color_of(color_dvars.dvar_inactive_value, defaults.dvar_inactive_value),
                .cmd_match = color_of(color_dvars.cmd_match, defaults.cmd_match),
                .ghost = color_of(color_dvars.ghost, defaults.ghost),
                .selected = color_of(color_dvars.selected, defaults.selected),
            };
        }

        const game::Dvar* register_color_dvar(
            const char* const name,
            const ImVec4 value,
            const char* const description
        ) {
            return game::dvar_register_vec4(
                name,
                value.x,
                value.y,
                value.z,
                value.w,
                0.0f,
                1.0f,
                game::DvarFlags::archive,
                description
            );
        }

        void register_console_dvars() {
            constexpr gui::Console::Colors defaults{};

            color_dvars = {
                .input_box = register_color_dvar("con_inputBoxColor", defaults.input_box, "color of console input box"),
                .input_hint_box = register_color_dvar(
                    "con_inputHintBoxColor",
                    defaults.input_hint_box,
                    "color of console input hint box"
                ),
                .output_bar = register_color_dvar("con_outputBarColor", defaults.output_bar, "color of console output bar"),
                .output_slider = register_color_dvar(
                    "con_outputSliderColor",
                    defaults.output_slider,
                    "color of console output slider"
                ),
                .output_window = register_color_dvar(
                    "con_outputWindowColor",
                    defaults.output_window,
                    "color of console output window"
                ),
                .dvar_match = register_color_dvar(
                    "con_inputDvarMatchColor",
                    defaults.dvar_match,
                    "color of console matched dvar"
                ),
                .dvar_value = register_color_dvar(
                    "con_inputDvarValueColor",
                    defaults.dvar_value,
                    "color of console matched dvar value"
                ),
                .dvar_inactive_value = register_color_dvar(
                    "con_inputDvarInactiveValueColor",
                    defaults.dvar_inactive_value,
                    "color of console inactive dvar value"
                ),
                .cmd_match = register_color_dvar(
                    "con_inputCmdMatchColor",
                    defaults.cmd_match,
                    "color of console matched command"
                ),
                .ghost = register_color_dvar("con_inputGhostColor", defaults.ghost, "color of console autofill text"),
                .selected = register_color_dvar(
                    "con_inputSelectedColor",
                    defaults.selected,
                    "color of console match selected with tab"
                ),
            };
        }

        [[nodiscard]] bool is_set_command(const std::string_view command) {
            return one_of(command, "set", "seta", "sets", "setu");
        }

        [[nodiscard]] std::string quote_if_needed(const std::string_view value) {
            if (value.empty() or value.contains(' ')) {
                return formatted("\"{}\"", value);
            }

            return std::string{value};
        }

        [[nodiscard]] std::string dvar_value_text(const game::Dvar& dvar, const game::DvarValue value) {
            const auto* const text = game::dvar_value_to_string(&dvar, value);

            return text != nullptr ? text : std::string{};
        }

        [[nodiscard]] std::vector<gui::Console::Match> dvar_matches() {
            const auto all = dvar::all();
            std::vector<gui::Console::Match> matches{};
            matches.reserve(all.size());

            for (const auto* const dvar : all) {
                if (dvar->name != nullptr and *dvar->name != '\0') {
                    matches.push_back({
                        .name = dvar->name,
                        .value = dvar_value_text(*dvar, dvar->current),
                        .detail = std::string{dvar::help(*dvar)},
                        .kind = gui::Console::MatchKind::dvar,
                    });
                }
            }

            return matches;
        }

        [[nodiscard]] std::vector<gui::Console::Match> entries() {
            auto matches = dvar_matches();

            for (const auto* const cmd : command::all()) {
                if (cmd->name != nullptr and *cmd->name != '\0') {
                    matches.push_back({
                        .name = cmd->name,
                        .kind = gui::Console::MatchKind::command,
                    });
                }
            }

            return matches;
        }

        void ensure_arenas() {
            if (*game::ui_map_count.get() == 0 and not arenas_requested.exchange(true)) {
                tasks::main.once([] {
                    level::load_arenas();
                });
            }
        }

        [[nodiscard]] std::vector<gui::Console::Match> map_matches() {
            ensure_arenas();

            return level::maps()
                | std::views::transform([](level::Named& entry) {
                    return gui::Console::Match{
                        .name = std::move(entry.id),
                        .value = std::move(entry.label),
                        .kind = gui::Console::MatchKind::argument,
                    };
                })
                | std::ranges::to<std::vector>();
        }

        [[nodiscard]] std::vector<gui::Console::Match> game_type_matches() {
            ensure_arenas();

            return level::game_types()
                | std::views::transform([](level::Named& entry) {
                    return gui::Console::Match{
                        .name = std::move(entry.id),
                        .value = std::move(entry.label),
                        .kind = gui::Console::MatchKind::argument,
                    };
                })
                | std::ranges::to<std::vector>();
        }

        [[nodiscard]] std::vector<gui::Console::Match> key_matches() {
            std::vector<gui::Console::Match> matches{};

            for (const auto key : keys::all()) {
                const auto* const name = game::key_keynum_to_string(key, 0, 1);

                if (name == nullptr or *name == '\0') {
                    continue;
                }

                const std::string_view text{name};

                if (text.contains("UNKNOWN") or std::ranges::contains(matches, text, &gui::Console::Match::name)) {
                    continue;
                }

                matches.push_back({
                    .name = std::string{text},
                    .kind = gui::Console::MatchKind::argument,
                });
            }

            return matches;
        }

        [[nodiscard]] std::vector<gui::Console::Match> dvar_values(const game::Dvar& dvar) {
            std::vector<gui::Console::Match> values{};
            const auto current = dvar_value_text(dvar, dvar.current);
            const auto reset = dvar_value_text(dvar, dvar.reset);

            const auto describe = [&](const std::string_view value, const std::string_view fallback = {}) {
                if (value == current and value == reset) {
                    return std::string{"current, default"};
                }

                if (value == current) {
                    return std::string{"current"};
                }

                if (value == reset) {
                    return std::string{"default"};
                }

                return std::string{fallback};
            };

            switch (dvar.type) {
                case game::DvarType::boolean:
                    if (dvar.current.boolean) {
                        values.push_back({
                            .name = "0",
                            .value = describe("0", "false"),
                            .kind = gui::Console::MatchKind::argument,
                        });
                        values.push_back({
                            .name = "1",
                            .value = describe("1", "true"),
                            .kind = gui::Console::MatchKind::argument,
                        });
                    } else {
                        values.push_back({
                            .name = "1",
                            .value = describe("1", "true"),
                            .kind = gui::Console::MatchKind::argument,
                        });
                        values.push_back({
                            .name = "0",
                            .value = describe("0", "false"),
                            .kind = gui::Console::MatchKind::argument,
                        });
                    }

                    break;

                case game::DvarType::enumeration: {
                    if (dvar.domain.enumeration.strings != nullptr and dvar.domain.enumeration.count > 0) {
                        const std::span strings{
                            dvar.domain.enumeration.strings,
                            static_cast<std::size_t>(dvar.domain.enumeration.count),
                        };

                        for (const auto* const value : strings) {
                            if (value != nullptr) {
                                values.push_back({
                                    .name = quote_if_needed(value),
                                    .value = describe(value),
                                    .kind = gui::Console::MatchKind::argument,
                                });
                            }
                        }
                    }

                    break;
                }

                default:
                    values.push_back({
                        .name = quote_if_needed(current),
                        .value = current == reset ? "current, default" : "current",
                        .kind = gui::Console::MatchKind::argument,
                    });

                    if (current != reset) {
                        values.push_back({
                            .name = quote_if_needed(reset),
                            .value = "default",
                            .kind = gui::Console::MatchKind::argument,
                        });
                    }

                    break;
            }

            return values;
        }

        [[nodiscard]] std::vector<gui::Console::Match> dvar_arguments(
            const std::string_view name,
            const game::Dvar& dvar
        ) {
            if (iequals(name, "g_gametype") or iequals(name, "ui_gametype")) {
                return game_type_matches();
            }

            if (iequals(name, "ui_mapname")) {
                return map_matches();
            }

            return dvar_values(dvar);
        }

        [[nodiscard]] std::vector<gui::Console::Match> arguments(const gui::Console::Context& context) {
            const auto& [cmd, args, arg_index] = context;

            if (is_set_command(cmd) or one_of(cmd, "toggle", "togglep", "reset", "setfromdvar", "vstr")) {
                if (arg_index == 1uz or (cmd == "setfromdvar" and arg_index == 2uz)) {
                    return dvar_matches();
                }

                if (arg_index == 2uz and is_set_command(cmd) and not args.empty()) {
                    if (const auto* const dvar = game::dvar_find_var(args.front().c_str())) {
                        return dvar_arguments(args.front(), *dvar);
                    }
                }

                return {};
            }

            if (cmd == "map") {
                if (arg_index == 1uz) {
                    return map_matches();
                }

                if (arg_index == 2uz) {
                    return game_type_matches();
                }

                return {};
            }

            if (one_of(cmd, "bind", "unbind")) {
                return arg_index == 1uz ? key_matches() : std::vector<gui::Console::Match>{};
            }

            if (arg_index == 1uz) {
                if (const auto* const dvar = game::dvar_find_var(cmd.c_str())) {
                    return dvar_arguments(cmd, *dvar);
                }
            }

            return {};
        }

        [[nodiscard]] std::optional<gui::Console::DvarInfo> dvar_info(const CStringView name) {
            const auto* const dvar = game::dvar_find_var(name.c_str());

            if (dvar == nullptr) {
                return std::nullopt;
            }

            return gui::Console::DvarInfo{
                .name = dvar->name,
                .value = dvar_value_text(*dvar, dvar->current),
                .reset = dvar_value_text(*dvar, dvar->reset),
                .description = std::string{dvar::help(*dvar)},
                .domain = dvar::domain_text(*dvar),
                .enumeration = dvar->type == game::DvarType::enumeration,
            };
        }

        [[nodiscard]] std::optional<std::string> command_name(const CStringView name) {
            for (const auto* cmd = *game::cmd_functions.get(); cmd != nullptr; cmd = cmd->next) {
                if (cmd->name != nullptr and iequals(cmd->name, name)) {
                    return std::string{cmd->name};
                }
            }

            return std::nullopt;
        }

        [[nodiscard]] std::vector<std::string> split_words(const std::string_view text) {
            std::vector<std::string> words{};
            std::string current{};

            for (const auto character : text) {
                if (one_of(character, ' ', '\t')) {
                    if (not current.empty()) {
                        words.push_back(std::move(current));
                        current.clear();
                    }
                } else {
                    current.push_back(character);
                }
            }

            if (not current.empty()) {
                words.push_back(std::move(current));
            }

            return words;
        }

        [[nodiscard]] std::optional<std::string_view> bool_alias(const std::string_view value) {
            if (iequals(value, "true") or iequals(value, "on") or iequals(value, "yes")) {
                return "1";
            }

            if (iequals(value, "false") or iequals(value, "off") or iequals(value, "no")) {
                return "0";
            }

            return std::nullopt;
        }

        [[nodiscard]] std::string prepare_command(const std::string_view input) {
            auto start = input.find_first_not_of(" \t");

            if (start == std::string_view::npos) {
                return {};
            }

            if (one_of(input[start], '/', '\\')) {
                ++start;
            }

            const auto text = input.substr(start);

            if (text.contains('"')) {
                return std::string{text};
            }

            std::string output{};

            for (const auto part : text | std::views::split(';')) {
                const std::string_view segment{part};

                if (not output.empty()) {
                    output.push_back(';');
                }

                auto words = split_words(segment);
                auto changed = false;
                auto value_index = 1uz;

                if (words.size() >= 3uz) {
                    const auto lower_cmd = words.front()
                        | std::views::transform(ascii_lower)
                        | std::ranges::to<std::string>();

                    if (is_set_command(lower_cmd)) {
                        value_index = 2uz;
                    }
                }

                if (words.size() == value_index + 1uz) {
                    const auto* const dvar = game::dvar_find_var(words[value_index - 1uz].c_str());

                    if (dvar != nullptr and dvar->type == game::DvarType::boolean) {
                        if (const auto replacement = bool_alias(words[value_index])) {
                            words[value_index] = *replacement;
                            changed = true;
                        }
                    }
                }

                if (not changed) {
                    output.append(segment);
                } else {
                    output.append(words | joined(" "));
                }
            }

            return output;
        }

        void run(const CStringView line) {
            auto prepared = prepare_command(line);

            if (prepared.empty()) {
                return;
            }

            const auto stripped = trimmed(prepared);

            if (stripped.empty()) {
                return;
            }

            if (stripped.find_first_of(" \t;") == std::string_view::npos) {
                const std::string single{stripped};

                if (const auto* const dvar = game::dvar_find_var(single.c_str())) {
                    const auto [value, reset, domain, help] = dvar::description(*dvar);
                    log::info("\"{}\" is: \"{}\" default: \"{}\"", dvar->name, value, reset);

                    if (not help.empty()) {
                        log::info("{}", help);
                    }

                    log::info("   {}", domain);

                    return;
                }
            }

            command::execute(std::move(prepared));
        }

        gui::Console console{{
            .prompt = formatted("Crystal: {}>", mod::version),
            .branding = "Crystal ",
            .entries = entries,
            .arguments = arguments,
            .show_argument_list = [](const std::string_view command, const std::size_t arg_index) {
                return not (arg_index == 1uz and one_of(command, "map", "ui_mapname"));
            },
            .dvar_info = dvar_info,
            .command_name = command_name,
            .append_space = [](const std::string_view command, const std::size_t arg_index) {
                return arg_index == 1uz and (is_set_command(command) or one_of(command, "setfromdvar", "bind"));
            },
            .generation = [] {
                return static_cast<std::uint32_t>(*game::ui_map_count.get() + *game::ui_game_type_count.get());
            },
            .colors = console_colors,
            .run = run,
        }};

        struct IngameConsole : Component<IngameConsole> {
            struct Hooks {
                static void com_register_dvars(const auto next) {
                    next();
                    register_console_dvars();
                }
            };

            struct Commands {
                static void clear(command::Console) {
                    console.clear();
                }
            };

            static void draw() {
                console.frame();
            }
        };
    }
}
