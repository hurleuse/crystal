#include <imgui_stdlib.h>

#include "current.hpp"
#include "gui/console.hpp"
#include "gui/theme.hpp"

namespace crystal::gui {
    namespace {
        enum class Mode {
            closed,
            bar,
            expanded,
        };

        constexpr auto max_suggestions = 8z;
        constexpr auto longest_detail = 48uz;

        constexpr reflect::EnumArray<log::Level, ImVec4> level_colors{{
            theme::muted,
            theme::text,
            theme::yellow,
            theme::red,
        }};

        [[nodiscard]] constexpr std::string_view command_word(const std::string_view line) {
            const auto command = trimmed(line);

            return command.substr(0uz, command.find(' '));
        }

        [[nodiscard]] constexpr std::string completed(const std::string_view line, const std::string_view name) {
            const auto start = std::min(line.find_first_not_of(' '), line.size());
            const auto rest = line.substr(std::min(line.find(' ', start), line.size()));

            return std::string{name} + std::string{rest.empty() ? std::string_view{" "} : rest};
        }

        static_assert(command_word(" cg_fov 90") == "cg_fov" and command_word("").empty());
        static_assert(completed("cg", "cg_fov") == "cg_fov " and completed(" cg 90", "cg_fov") == "cg_fov 90");

        [[nodiscard]] std::string text_of(const ImGuiInputTextCallbackData& data) {
            return {data.Buf, static_cast<std::size_t>(data.BufTextLen)};
        }

        void replace(ImGuiInputTextCallbackData& data, const std::string_view text) {
            data.DeleteChars(0, data.BufTextLen);
            data.InsertChars(0, text.data(), text.data() + text.size());
        }

        void plain(const std::string_view line, const ImVec4& color) {
            ImGui::PushStyleColor(ImGuiCol_Text, color);
            const scope_exit pop_color{[] { ImGui::PopStyleColor(); }};
            ImGui::TextUnformatted(line.data(), line.data() + line.size());
        }
    }

    struct Console::State {
        Commands commands;
        input::Key toggle;
        Mode mode{};
        std::string draft{};
        std::string typed{};
        std::vector<std::string> entered{};
        std::optional<std::string> searched{};
        std::vector<std::string> suggestions{};
        std::ptrdiff_t browsed{};

        [[nodiscard]] std::string entry(const std::ptrdiff_t offset) const {
            return offset < 0z ? entered.end()[offset] : completed(typed, suggestions.begin()[offset - 1z]);
        }

        void search(const std::string_view word) {
            if (searched == word) {
                return;
            }

            suggestions = word.empty() ? std::vector<std::string>{} : commands.matching(word);
            searched = word;

            if (browsed > std::ssize(suggestions)) {
                browsed = 0z;
            }
        }

        void submit(const std::string_view line) {
            const auto& text = entered.emplace_back(line);
            log::info("]{}", text);
            browsed = 0z;
            commands.run(text);
        }

        void browse(ImGuiInputTextCallbackData& data, const bool up) {
            const auto next = std::clamp(browsed + (up ? -1z : 1z), -std::ssize(entered), std::ssize(suggestions));

            if (next == browsed) {
                return;
            }

            if (browsed == 0z) {
                typed = up ? std::string{} : text_of(data);
            }

            browsed = next;
            replace(data, browsed == 0z ? typed : entry(browsed));
        }

        int edit(ImGuiInputTextCallbackData& data) {
            switch (data.EventFlag) {
                case ImGuiInputTextFlags_CallbackCharFilter:
                    return ImGui::IsKeyDown(toggle) or ImGui::IsKeyReleased(toggle) ? 1 : 0;

                case ImGuiInputTextFlags_CallbackEdit:
                    browsed = 0z;
                    break;

                case ImGuiInputTextFlags_CallbackCompletion:
                    if (not suggestions.empty()) {
                        if (browsed <= 0z) {
                            typed = text_of(data);
                        }

                        replace(data, entry(std::max(browsed, 1z)));
                        browsed = 0z;
                    }

                    break;

                case ImGuiInputTextFlags_CallbackHistory:
                    browse(data, data.EventKey == ImGuiKey_UpArrow);
                    break;
            }

            return 0;
        }

        void show_suggestions() const {
            ImGui::SetNextWindowPos(ImGui::GetCursorScreenPos());
            if (not ImGui::BeginTooltip()) {
                return;
            }

            const scope_exit end_tooltip{ImGui::EndTooltip};

            const auto first = std::max(browsed - max_suggestions, 0z);
            const auto visible = suggestions | std::views::drop(first) | std::views::take(max_suggestions);

            const auto details = visible
                | std::views::transform(commands.described)
                | std::ranges::to<std::vector>();

            const auto widest = std::ranges::max(details | std::views::transform(std::ranges::size));
            const auto columns = static_cast<int>(1uz + widest);

            if (ImGui::BeginTable("suggestions", columns, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoHostExtendX)) {
                const scope_exit end_table{ImGui::EndTable};

                for (const auto& [index, name, notes] : std::views::zip(std::views::iota(first), visible, details)) {
                    ImGui::TableNextRow();

                    if (index + 1z == browsed) {
                        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(theme::highlight));
                    }

                    ImGui::TableNextColumn();
                    plain(name, theme::accent);

                    for (const auto& [place, note] : notes | std::views::enumerate) {
                        ImGui::TableNextColumn();
                        plain(elided(note, longest_detail), place == 0z ? theme::text : theme::muted);
                    }
                }
            }

            if (const auto shown = std::ranges::ssize(visible); shown != std::ssize(suggestions)) {
                plain(formatted("{} to {} of {}", first + 1z, first + shown, suggestions.size()), theme::muted);
            }
        }

        void prompt() {
            constexpr auto flags = ImGuiInputTextFlags_EnterReturnsTrue
                | ImGuiInputTextFlags_CallbackCharFilter
                | ImGuiInputTextFlags_CallbackCompletion
                | ImGuiInputTextFlags_CallbackEdit
                | ImGuiInputTextFlags_CallbackHistory;

            constexpr auto edited = [](ImGuiInputTextCallbackData* const data) {
                return static_cast<State*>(data->UserData)->edit(*data);
            };

            if (not ImGui::IsAnyItemActive()) {
                ImGui::SetKeyboardFocusHere();
            }

            ImGui::SetNextItemWidth(-std::numeric_limits<float>::min());

            if (ImGui::InputTextWithHint("##input", "command or variable", &draft, flags, edited, this)) {
                if (const auto line = trimmed(draft); not line.empty()) {
                    submit(line);
                }

                draft.clear();
            }

            if (not suggestions.empty()) {
                show_suggestions();
            }
        }

        static void output() {
            const auto visible_child = ImGui::BeginChild("output");
            const scope_exit end_child{ImGui::EndChild};

            if (not visible_child) {
                return;
            }

            log::read([](const log::Lines& lines) {
                ImGuiListClipper clipper{};
                clipper.Begin(static_cast<int>(lines.size()));

                while (clipper.Step()) {
                    const auto visible = lines
                        | std::views::drop(clipper.DisplayStart)
                        | std::views::take(clipper.DisplayEnd - clipper.DisplayStart);

                    for (const auto& [level, text] : visible) {
                        plain({}, level_colors[level]);

                        for (const auto& [own, run] : current.markup(text)) {
                            ImGui::SameLine(0.0f, 0.0f);
                            plain(run, own.value_or(level_colors[level]));
                        }
                    }
                }
            });

            const auto pages = input::axis(ImGui::IsKeyPressed(ImGuiKey_PageUp), ImGui::IsKeyPressed(ImGuiKey_PageDown));

            if (pages != 0) {
                ImGui::SetScrollY(ImGui::GetScrollY() + static_cast<float>(pages) * ImGui::GetWindowHeight());
            } else if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
                ImGui::SetScrollHereY(1.0f);
            }
        }

        void frame() {
            const auto& io = ImGui::GetIO();
            const input::Binding toggles{{toggle}};

            if (mode == Mode::closed ? input::take(toggles) : input::pressed(toggles)) {
                const auto opened = io.KeyShift ? Mode::expanded : Mode::bar;
                mode = mode < opened ? opened : Mode::closed;
            }

            if (input::pressed(input::cancel)) {
                mode = Mode::closed;
            }

            if (mode == Mode::closed) {
                return;
            }

            input::take_everything();
            search(command_word(browsed > 0z ? typed : draft));

            const auto height = mode == Mode::expanded ? io.DisplaySize.y / 2.0f : 0.0f;
            constexpr auto flags = ImGuiWindowFlags_NoDecoration
                | ImGuiWindowFlags_NoMove
                | ImGuiWindowFlags_NoSavedSettings
                | ImGuiWindowFlags_NoBringToFrontOnFocus;

            ImGui::SetNextWindowPos({});
            ImGui::SetNextWindowSize({io.DisplaySize.x, height});

            const auto visible = ImGui::Begin("console", nullptr, flags);
            const scope_exit end_window{ImGui::End};

            if (not visible) {
                return;
            }

            prompt();

            if (mode == Mode::expanded) {
                output();
            }
        }
    };

    Console::Console(Commands commands, const input::Key toggle)
        : state_{std::make_unique<State>(std::move(commands), toggle)} {}

    Console::~Console() = default;

    void Console::frame() {
        state_->frame();
    }
}
