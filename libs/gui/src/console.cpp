#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <imgui.h>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>
#include <windows.h>

#include "core/log.hpp"
#include "core/ranges.hpp"
#include "core/reflect.hpp"
#include "core/scope.hpp"
#include "core/scoped_value.hpp"
#include "core/text.hpp"
#include "current.hpp"
#include "gui/canvas.hpp"
#include "gui/console.hpp"
#include "gui/theme.hpp"

namespace crystal::gui {
    namespace {
        constexpr auto max_buffer = 255uz;
        constexpr auto max_history = 64uz;
        constexpr auto max_hint_lines = 24uz;
        constexpr auto max_inline_value = 24uz;
        constexpr auto console_font = Font::geist_mono;
        constexpr auto font_size = 18.0f;
        constexpr auto unbounded = std::numeric_limits<float>::max();

        constexpr ImVec4 color_white{1.0f, 1.0f, 1.0f, 1.0f};
        constexpr ImVec4 color_title{0.9f, 0.9f, 0.0f, 1.0f};
        constexpr ImVec4 color_highlight{1.0f, 1.0f, 1.0f, 0.12f};

        constexpr reflect::EnumArray<log::Level, ImVec4> level_colors{{
            theme::muted,
            color_white,
            theme::yellow,
            theme::red,
        }};

        struct QueryResult {
            std::string head;
            std::string token;
            std::string command;
            std::size_t arg_index{};
            std::vector<Console::Match> matches;
            std::ptrdiff_t selected = -1z;
            bool show_list = true;
        };

        struct CycleState {
            std::string output;
            QueryResult base;
        };

        struct SuggestionCache {
            bool valid{};
            std::string input;
            std::uint32_t generation{};
            QueryResult result;
            std::optional<Console::DvarInfo> dvar_info;
            std::optional<std::string> command_name;
        };

        [[nodiscard]] constexpr bool is_separator(const char character) {
            return one_of(character, ' ', '\t');
        }

        [[nodiscard]] constexpr std::string to_lower(const std::string_view text) {
            return text | std::views::transform(ascii_lower) | std::ranges::to<std::string>();
        }

        [[nodiscard]] constexpr bool iless(const std::string_view left, const std::string_view right) {
            return std::ranges::lexicographical_compare(left, right, {}, ascii_lower, ascii_lower);
        }

        [[nodiscard]] constexpr std::size_t find_segment_start(const std::string_view input) {
            auto in_quotes = false;
            std::size_t start{};

            for (const auto [index, character] : std::views::enumerate(input)) {
                if (character == '"') {
                    in_quotes = not in_quotes;
                } else if (character == ';' and not in_quotes) {
                    start = static_cast<std::size_t>(index) + 1uz;
                }
            }

            return start;
        }

        [[nodiscard]] std::vector<std::string> split_words(const std::string_view text) {
            std::vector<std::string> words{};
            std::string current_word{};

            for (const auto character : text) {
                if (is_separator(character)) {
                    if (not current_word.empty()) {
                        words.push_back(std::move(current_word));
                        current_word.clear();
                    }
                } else {
                    current_word.push_back(character);
                }
            }

            if (not current_word.empty()) {
                words.push_back(std::move(current_word));
            }

            return words;
        }

        [[nodiscard]] std::vector<Console::Match> filter_matches(
            std::vector<Console::Match> candidates,
            const std::string_view token,
            const bool keep_order
        ) {
            std::vector<Console::Match> prefix{};
            std::vector<Console::Match> contains{};

            for (auto& candidate : candidates) {
                if (istarts_with(candidate.name, token)) {
                    prefix.push_back(std::move(candidate));
                } else if (icontains(candidate.name, token)) {
                    contains.push_back(std::move(candidate));
                }
            }

            if (not keep_order) {
                const auto by_name = [](const Console::Match& left, const Console::Match& right) {
                    return iless(left.name, right.name);
                };

                std::ranges::sort(prefix, by_name);
                std::ranges::sort(contains, by_name);
            }

            prefix.append_range(std::views::as_rvalue(contains));

            return prefix;
        }

        [[nodiscard]] std::string_view ghost_text(const QueryResult& result) {
            if (result.selected >= 0z or result.matches.empty() or (result.token.empty() and result.arg_index == 0uz)) {
                return {};
            }

            const auto& best = result.matches.front().name;

            if (best.size() <= result.token.size() or not istarts_with(best, result.token)) {
                return {};
            }

            return std::string_view{best}.substr(result.token.size());
        }

        [[nodiscard]] std::string clipboard_text() {
            if (::OpenClipboard(nullptr) == 0) {
                return {};
            }

            const scope_exit close_clipboard{[] { ::CloseClipboard(); }};
            const auto handle = ::GetClipboardData(CF_TEXT);

            if (handle == nullptr) {
                return {};
            }

            const auto* const locked = static_cast<const char*>(::GlobalLock(handle));

            if (locked == nullptr) {
                return {};
            }

            const scope_exit unlock{[handle] { ::GlobalUnlock(handle); }};

            return locked;
        }

        [[nodiscard]] std::size_t line_count(const std::string_view text) {
            return text.empty() ? 1uz : static_cast<std::size_t>(std::ranges::count(text, '\n')) + 1uz;
        }

        struct Painter {
            Canvas canvas;
            ImVec2 screen_min;
            ImVec2 screen_max;
            float font_height;
            float input_x;
            float input_y;
            Console::Colors colors;

            [[nodiscard]] float raw_width(const std::string_view text) const {
                if (text.empty()) {
                    return 0.0f;
                }

                const auto pixels = font_height * canvas.scale;

                return theme::face(console_font)->CalcTextSizeA(
                    pixels,
                    unbounded,
                    0.0f,
                    text.data(),
                    text.data() + text.size()
                ).x / canvas.scale;
            }

            void draw_box(const float x, const float y, const float w, const float h, const ImVec4& color) const {
                const ImVec4 dark{color.x * 0.5f, color.y * 0.5f, color.z * 0.5f, color.w};

                const auto fill = [&](const ImVec2 position, const ImVec2 size, const ImVec4& tint) {
                    canvas.fill(
                        {
                            .area = {
                                .position = position,
                                .size = size,
                            },
                            .radius = 0.0f,
                        },
                        tint
                    );
                };

                fill({x, y}, {w, h}, color);
                fill({x, y}, {2.0f, h}, dark);
                fill({x + w - 2.0f, y}, {2.0f, h}, dark);
                fill({x, y}, {w, 2.0f}, dark);
                fill({x, y + h - 2.0f}, {w, 2.0f}, dark);
            }

            void draw_raw(
                const float x,
                const float y,
                const std::string_view text,
                const ImVec4& color,
                const float max_x = unbounded
            ) const {
                if (text.empty()) {
                    return;
                }

                auto* const face = theme::face(console_font);
                const auto pixels = font_height * canvas.scale;
                const auto position = canvas.point({x, y});
                const ImVec2 snapped{std::round(position.x), std::round(position.y)};
                const ScopedValue _{canvas.list->Flags, canvas.list->Flags | ImDrawFlags_TextNoPixelSnap};

                if (max_x < unbounded) {
                    const auto right = canvas.point({max_x, y + font_height + 2.0f});
                    const ImVec4 clip{snapped.x, snapped.y, right.x, right.y};

                    canvas.list->AddText(
                        face,
                        pixels,
                        snapped,
                        canvas.packed(color),
                        text.data(),
                        text.data() + text.size(),
                        0.0f,
                        &clip
                    );
                } else {
                    canvas.list->AddText(
                        face,
                        pixels,
                        snapped,
                        canvas.packed(color),
                        text.data(),
                        text.data() + text.size()
                    );
                }
            }

            [[nodiscard]] float hint_box_x() const {
                return input_x - 6.0f;
            }

            [[nodiscard]] float hint_box_width() const {
                return screen_max.x - hint_box_x();
            }

            [[nodiscard]] float hint_box_y(const float offset_y) const {
                return input_y + font_height + 9.0f + offset_y;
            }

            [[nodiscard]] float draw_hint_box(const std::size_t lines, const float offset_y = 0.0f) const {
                const auto height = static_cast<float>(lines) * font_height + 12.0f;
                draw_box(hint_box_x(), hint_box_y(offset_y), hint_box_width(), height, colors.input_hint_box);

                return height;
            }

            void draw_hint_text(
                const std::size_t line,
                const std::string_view text,
                const ImVec4& color,
                const float offset_x = 0.0f,
                const float offset_y = 0.0f,
                const float max_x = unbounded
            ) const {
                const auto x = input_x + offset_x;
                const auto y = hint_box_y(offset_y) + 6.0f + static_cast<float>(line) * font_height;
                const auto limit = std::min(max_x, screen_max.x - 6.0f);

                draw_raw(x, y, text, color, limit);
            }

            void draw_hint_highlight(const std::size_t line, const float offset_y = 0.0f) const {
                const auto y = hint_box_y(offset_y) + 6.0f + static_cast<float>(line) * font_height;
                const auto width = hint_box_width() - 8.0f;

                const Rounded highlight{
                    .area = {
                        .position = {input_x - 2.0f, y},
                        .size = {width, font_height},
                    },
                    .radius = 0.0f,
                };

                canvas.fill(highlight, color_highlight);
            }

            [[nodiscard]] ImVec4 match_color(const Console::Match& match) const {
                switch (match.kind) {
                    case Console::MatchKind::dvar:
                        return colors.dvar_match;
                    case Console::MatchKind::command:
                        return colors.cmd_match;
                    case Console::MatchKind::argument:
                        return color_white;
                }

                return color_white;
            }

            [[nodiscard]] float draw_dvar_details(const Console::DvarInfo& info) const {
                const auto height = draw_hint_box(3uz);
                const auto offset_value = std::floor((screen_max.x - input_x) / 4.0f);

                draw_hint_text(0uz, info.name, colors.dvar_match, 0.0f, 0.0f, input_x + offset_value - 6.0f);
                draw_hint_text(0uz, info.value, colors.dvar_value, offset_value);
                draw_hint_text(1uz, "  default", colors.dvar_inactive_value, 0.0f, 0.0f, input_x + offset_value - 6.0f);
                draw_hint_text(1uz, info.reset, colors.dvar_inactive_value, offset_value);
                draw_hint_text(2uz, info.description, color_white);

                const auto offset_y = height + 3.0f;
                const auto lines = line_count(info.domain);
                const auto domain_height = draw_hint_box(lines, offset_y);

                for (const auto [index, part] : std::views::enumerate(info.domain | std::views::split('\n'))) {
                    draw_hint_text(
                        static_cast<std::size_t>(index),
                        std::string_view{part},
                        colors.cmd_match,
                        0.0f,
                        offset_y
                    );
                }

                return offset_y + domain_height + 3.0f;
            }

            void draw_match_list(const QueryResult& result, const float offset_y = 0.0f) const {
                const auto& matches = result.matches;
                const auto visible = std::min(matches.size(), max_hint_lines);
                const auto hidden = matches.size() - visible;
                const auto first = result.selected >= static_cast<std::ptrdiff_t>(visible)
                    ? static_cast<std::size_t>(result.selected) - visible + 1uz
                    : 0uz;

                std::ignore = draw_hint_box(visible + (hidden > 0uz ? 1uz : 0uz), offset_y);

                const auto offset_value = std::floor((screen_max.x - input_x) / 4.0f);
                const auto offset_description = std::floor((screen_max.x - input_x) / 2.5f);

                for (const auto row : std::views::iota(0uz, visible)) {
                    const auto index = first + row;
                    const auto& match = matches[index];
                    const auto is_selected = static_cast<std::ptrdiff_t>(index) == result.selected;

                    if (is_selected) {
                        draw_hint_highlight(row, offset_y);
                    }

                    const auto name_color = is_selected ? colors.selected : match_color(match);
                    const auto has_second_column = match.kind == Console::MatchKind::dvar or not match.value.empty();
                    const auto name_limit = has_second_column ? input_x + offset_value - 6.0f : unbounded;

                    draw_hint_text(row, match.name, name_color, 0.0f, offset_y, name_limit);

                    if (match.kind == Console::MatchKind::dvar) {
                        const auto show_detail = not match.detail.empty() and match.value.size() < max_inline_value;
                        const auto value_limit = show_detail ? input_x + offset_description - 6.0f : unbounded;

                        draw_hint_text(row, match.value, colors.dvar_value, offset_value, offset_y, value_limit);

                        if (show_detail) {
                            draw_hint_text(row, match.detail, colors.dvar_value, offset_description, offset_y);
                        }
                    } else if (not match.value.empty()) {
                        draw_hint_text(row, match.value, colors.dvar_inactive_value, offset_value, offset_y);
                    }
                }

                if (hidden > 0uz) {
                    std::array<char, 64> more{};
                    const auto caption = format_into(more, "... {} more (tab to cycle)", hidden);

                    draw_hint_text(visible, caption, colors.dvar_inactive_value, 0.0f, offset_y);
                }
            }
        };
    }

    struct Console::State {
        Commands commands;
        input::Key toggle;
        bool is_open{};
        bool output_visible{};
        std::string buffer{};
        std::size_t cursor{};
        std::deque<std::string> history{};
        std::ptrdiff_t history_index = -1z;
        std::size_t display_line_offset{};
        bool follow_bottom = true;
        int visible_line_count{};
        double last_edit_time{};
        std::atomic<bool> clear_pending{};
        CycleState cycle{};
        SuggestionCache suggestions{};

        void clear_input() {
            buffer.clear();
            cursor = 0uz;
            cycle = {};
            suggestions.valid = false;
        }

        void set_buffer(const std::string_view text) {
            buffer.assign(text.substr(0uz, max_buffer));
            cursor = buffer.size();
            suggestions.valid = false;
        }

        void clear_state() {
            clear_input();
            history.clear();
            history_index = -1z;
            display_line_offset = 0uz;
            follow_bottom = true;
        }

        void clear_all() {
            log::clear();
            clear_state();
        }

        void toggle_console() {
            clear_input();
            history_index = -1z;
            output_visible = false;
            is_open = not is_open;
            last_edit_time = ImGui::GetTime();
        }

        void add_history(std::string input) {
            if (input.empty()) {
                return;
            }

            std::erase(history, input);
            history.push_front(std::move(input));

            if (history.size() > max_history) {
                history.pop_back();
            }
        }

        void submit(std::string input) {
            if (input.find_first_not_of(" \t") == std::string::npos) {
                return;
            }

            log::info("]{}", input);
            add_history(std::move(input));
            commands.run(history.front());
        }

        [[nodiscard]] bool should_append_space(const QueryResult& result) const {
            if (result.arg_index == 0uz) {
                return true;
            }

            return commands.append_space ? commands.append_space(result.command, result.arg_index) : false;
        }

        [[nodiscard]] QueryResult build_result(const std::string_view input) const {
            QueryResult result{};

            auto command_start = find_segment_start(input);

            while (command_start < input.size() and is_separator(input[command_start])) {
                ++command_start;
            }

            if (command_start < input.size() and one_of(input[command_start], '/', '\\')) {
                ++command_start;
            }

            const auto segment = input.substr(command_start);
            auto words = split_words(segment);
            const auto ends_with_space = not segment.empty() and is_separator(segment.back());

            if (not ends_with_space and not words.empty()) {
                result.token = std::move(words.back());
                words.pop_back();
            }

            result.head = std::string{input.substr(0uz, input.size() - result.token.size())};
            result.arg_index = words.size();

            if (result.arg_index == 0uz) {
                if (not result.token.empty() and commands.entries) {
                    result.command = result.token;
                    result.matches = filter_matches(commands.entries(), result.token, false);
                }

                return result;
            }

            result.command = to_lower(words.front());

            if (commands.arguments) {
                const Context context{
                    .command = result.command,
                    .args = {std::make_move_iterator(words.begin() + 1), std::make_move_iterator(words.end())},
                    .arg_index = result.arg_index,
                };

                result.matches = filter_matches(commands.arguments(context), result.token, true);
            }

            result.show_list = commands.show_argument_list
                ? commands.show_argument_list(result.command, result.arg_index)
                : true;

            return result;
        }

        [[nodiscard]] QueryResult query(const std::string_view input) const {
            if (not cycle.output.empty() and input == cycle.output) {
                return cycle.base;
            }

            return build_result(input);
        }

        [[nodiscard]] std::string complete(const std::string_view input, const bool reverse) {
            if (not cycle.output.empty() and input == cycle.output and not cycle.base.matches.empty()) {
                const auto count = std::ssize(cycle.base.matches);
                cycle.base.selected = (cycle.base.selected + (reverse ? -1z : 1z) + count) % count;
                cycle.output = (
                    cycle.base.head + cycle.base.matches[static_cast<std::size_t>(cycle.base.selected)].name
                ).substr(0uz, max_buffer);

                return cycle.output;
            }

            cycle = {};
            auto base = build_result(input);

            if (base.matches.empty()) {
                return std::string{input};
            }

            if (base.matches.size() == 1uz) {
                auto output = base.head + base.matches.front().name;

                if (should_append_space(base)) {
                    output.push_back(' ');
                }

                output.resize(std::min(output.size(), max_buffer));

                return output;
            }

            base.selected = reverse ? std::ssize(base.matches) - 1z : 0z;
            cycle.output = (
                base.head + base.matches[static_cast<std::size_t>(base.selected)].name
            ).substr(0uz, max_buffer);
            cycle.base = std::move(base);

            return cycle.output;
        }

        void insert_char(const char character) {
            if (buffer.size() >= max_buffer) {
                return;
            }

            buffer.insert(cursor, 1uz, character);
            ++cursor;
            cycle = {};
            suggestions.valid = false;
            last_edit_time = ImGui::GetTime();
        }

        void scroll_output(const std::ptrdiff_t delta) {
            log::read([&](const log::Lines& lines) {
                const auto visible = static_cast<std::size_t>(std::max(visible_line_count, 0));
                const auto max_offset = lines.size() > visible ? lines.size() - visible : 0uz;

                if (follow_bottom) {
                    display_line_offset = max_offset;
                }

                const auto next = std::clamp(
                    static_cast<std::ptrdiff_t>(display_line_offset) + delta,
                    0z,
                    static_cast<std::ptrdiff_t>(max_offset)
                );

                display_line_offset = static_cast<std::size_t>(next);
                follow_bottom = display_line_offset >= max_offset;
            });
        }

        void handle_input() {
            const auto& io = ImGui::GetIO();
            const auto ctrl = io.KeyCtrl and not io.KeyAlt;

            if (not ctrl and not ImGui::IsKeyDown(toggle) and not ImGui::IsKeyReleased(toggle)) {
                for (const auto unit : io.InputQueueCharacters) {
                    if (between(unit, ImWchar{' '}, ImWchar{'~'}) and not one_of(unit, ImWchar{'`'}, ImWchar{'~'})) {
                        insert_char(static_cast<char>(unit));
                    }
                }
            }

            if (ImGui::IsKeyPressed(ImGuiKey_Tab, true)) {
                set_buffer(complete(buffer, io.KeyShift));
                last_edit_time = ImGui::GetTime();
            }

            if (ctrl and ImGui::IsKeyPressed(ImGuiKey_V, true)) {
                for (const auto character : clipboard_text()) {
                    if (between(character, ' ', '~') and not one_of(character, '`', '~')) {
                        insert_char(character);
                    }
                }
            }

            if (ctrl and ImGui::IsKeyPressed(ImGuiKey_C, false)) {
                clear_all();

                return;
            }

            if (
                ImGui::IsKeyPressed(ImGuiKey_Backspace, true)
                or (ctrl and ImGui::IsKeyPressed(ImGuiKey_H, true))
            ) {
                if (cursor > 0uz) {
                    buffer.erase(cursor - 1uz, 1uz);
                    --cursor;
                    cycle = {};
                    suggestions.valid = false;
                    last_edit_time = ImGui::GetTime();
                }
            }

            if (ImGui::IsKeyPressed(ImGuiKey_Delete, true) and cursor < buffer.size()) {
                buffer.erase(cursor, 1uz);
                cycle = {};
                suggestions.valid = false;
                last_edit_time = ImGui::GetTime();
            }

            if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true) and cursor > 0uz) {
                --cursor;
                last_edit_time = ImGui::GetTime();
            }

            if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true) and cursor < buffer.size()) {
                ++cursor;
                last_edit_time = ImGui::GetTime();
            }

            if (ImGui::IsKeyPressed(ImGuiKey_Home, false)) {
                cursor = 0uz;
                last_edit_time = ImGui::GetTime();
            }

            if (ImGui::IsKeyPressed(ImGuiKey_End, false)) {
                cursor = buffer.size();
                last_edit_time = ImGui::GetTime();
            }

            if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, true)) {
                if (++history_index >= std::ssize(history)) {
                    history_index = std::ssize(history) - 1z;
                }

                clear_input();

                if (history_index >= 0z) {
                    set_buffer(history[static_cast<std::size_t>(history_index)]);
                }

                last_edit_time = ImGui::GetTime();
            } else if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, true)) {
                history_index = std::max(history_index - 1z, -1z);
                clear_input();

                if (history_index >= 0z) {
                    set_buffer(history[static_cast<std::size_t>(history_index)]);
                }

                last_edit_time = ImGui::GetTime();
            }

            if (output_visible) {
                const auto key_scroll = input::axis(
                    ImGui::IsKeyPressed(ImGuiKey_PageUp, true),
                    ImGui::IsKeyPressed(ImGuiKey_PageDown, true)
                );
                const auto wheel_scroll = io.MouseWheel > 0.0f
                    ? -std::max(1, static_cast<int>(io.MouseWheel))
                    : io.MouseWheel < 0.0f
                        ? std::max(1, static_cast<int>(-io.MouseWheel))
                        : 0;

                if (const auto delta = key_scroll + wheel_scroll; delta != 0) {
                    scroll_output(delta);
                }
            }

            if (ImGui::IsKeyPressed(ImGuiKey_Enter, false) or ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false)) {
                auto line = std::move(buffer);
                history_index = -1z;
                clear_input();
                submit(std::move(line));
                last_edit_time = ImGui::GetTime();
            }
        }

        void draw_output_window(const Painter& painter) {
            const auto& [min_x, min_y] = painter.screen_min;
            const auto& [max_x, max_y] = painter.screen_max;

            painter.draw_box(min_x, min_y + 32.0f, max_x - min_x, (max_y - min_y) - 32.0f, painter.colors.output_window);

            const auto x = min_x + 6.0f;
            const auto y = min_y + 32.0f + 6.0f;
            const auto width = (max_x - min_x) - 12.0f;
            const auto height = ((max_y - min_y) - 32.0f) - 12.0f;

            painter.draw_raw(x, y + height - painter.font_height, commands.branding, color_title);

            log::read([&](const log::Lines& lines) {
                const auto visible = static_cast<std::size_t>(std::max(visible_line_count, 0));
                const auto max_offset = lines.size() > visible ? lines.size() - visible : 0uz;

                if (follow_bottom or display_line_offset > max_offset) {
                    display_line_offset = max_offset;
                }

                const auto bar_x = x + width - 10.0f;
                painter.draw_box(bar_x, y, 10.0f, height, painter.colors.output_bar);

                auto thumb_y = y;
                auto thumb_height = height;

                if (visible > 0uz and lines.size() > visible and height > 0.0f) {
                    const auto ratio = static_cast<float>(visible) / static_cast<float>(lines.size());
                    thumb_height = std::clamp(height * ratio, std::min(4.0f, height), height);
                    const auto remaining = height - thumb_height;
                    const auto above = static_cast<float>(display_line_offset) / static_cast<float>(max_offset);
                    thumb_y = y + remaining * above;
                }

                painter.draw_box(bar_x, thumb_y, 10.0f, thumb_height, painter.colors.output_slider);

                if (visible == 0uz) {
                    return;
                }

                const auto bottom_offset = lines.size() >= visible
                    ? 0.0f
                    : painter.font_height * static_cast<float>(visible - lines.size());
                const Rect text_area{
                    .position = {x, y},
                    .size = {width - 14.0f, static_cast<float>(visible) * painter.font_height},
                };

                painter.canvas.clipped(text_area, [&] {
                    for (const auto row : std::views::iota(0uz, visible)) {
                        const auto index = row + display_line_offset;

                        if (index >= lines.size()) {
                            break;
                        }

                        const auto& [level, text] = lines[index];
                        const Label label{
                            .font = console_font,
                            .size = painter.font_height,
                            .color = level_colors[level],
                        };
                        const auto line_y = y + static_cast<float>(row) * painter.font_height + bottom_offset;

                        painter.canvas.text({x, line_y}, text, label);
                    }
                });
            });
        }

        static void draw_command_hints(const Painter& painter, const SuggestionCache& cache) {
            if (cache.dvar_info) {
                std::ignore = painter.draw_dvar_details(*cache.dvar_info);

                return;
            }

            painter.draw_match_list(cache.result);
        }

        static void draw_argument_hints(const Painter& painter, const SuggestionCache& cache) {
            const auto& result = cache.result;
            auto offset_y = 0.0f;

            if (cache.dvar_info) {
                offset_y = painter.draw_dvar_details(*cache.dvar_info);

                if (not result.show_list or result.matches.size() <= 2uz or cache.dvar_info->enumeration) {
                    return;
                }
            } else if (not result.show_list) {
                return;
            }

            if (offset_y == 0.0f and result.matches.empty()) {
                if (cache.command_name) {
                    std::ignore = painter.draw_hint_box(1uz);
                    painter.draw_hint_text(0uz, *cache.command_name, painter.colors.cmd_match);
                }

                return;
            }

            if (not result.matches.empty()) {
                painter.draw_match_list(result, offset_y);
            }
        }

        void refresh_suggestions(const std::uint32_t generation) {
            suggestions.result = query(buffer);
            suggestions.input = buffer;
            suggestions.generation = generation;
            suggestions.dvar_info.reset();
            suggestions.command_name.reset();

            const auto& result = suggestions.result;

            if (result.arg_index == 0uz) {
                if (result.matches.size() == 1uz and result.matches.front().kind == MatchKind::dvar and commands.dvar_info) {
                    suggestions.dvar_info = commands.dvar_info(result.matches.front().name);
                }
            } else {
                if (result.arg_index == 1uz and commands.dvar_info) {
                    suggestions.dvar_info = commands.dvar_info(result.command);
                }

                if (not suggestions.dvar_info and result.show_list and result.matches.empty() and commands.command_name) {
                    suggestions.command_name = commands.command_name(result.command);
                }
            }

            suggestions.valid = true;
        }

        void draw_input(Painter& painter) {
            const auto& [min_x, min_y] = painter.screen_min;
            const auto& [max_x, _] = painter.screen_max;

            painter.input_x = min_x + 6.0f;
            painter.input_y = min_y + 6.0f;
            painter.draw_box(
                painter.input_x - 6.0f,
                painter.input_y - 6.0f,
                max_x - min_x,
                painter.font_height + 12.0f,
                painter.colors.input_box
            );

            painter.draw_raw(painter.input_x, painter.input_y, commands.prompt, color_title);
            painter.input_x += painter.raw_width(commands.prompt) + 6.0f;

            const auto text_right = max_x - 6.0f;
            painter.draw_raw(painter.input_x, painter.input_y, buffer, color_white, text_right);

            const auto blink_elapsed = ImGui::GetTime() - last_edit_time;

            if (blink_elapsed < 0.5 or std::fmod(blink_elapsed, 1.0) < 0.5) {
                const auto cursor_x = painter.input_x
                    + painter.raw_width(std::string_view{buffer}.substr(0uz, cursor))
                    - painter.raw_width("|") * 0.5f;
                painter.draw_raw(cursor_x, painter.input_y, "|", color_white, text_right);
            }

            if (buffer.empty()) {
                return;
            }

            const auto generation = commands.generation ? commands.generation() : 0u;

            if (not suggestions.valid or suggestions.input != buffer or suggestions.generation != generation) {
                refresh_suggestions(generation);
            }

            const auto& result = suggestions.result;

            if (cursor == buffer.size()) {
                if (const auto ghost = ghost_text(result); not ghost.empty()) {
                    const auto x = painter.input_x + painter.raw_width(buffer);
                    painter.draw_raw(x, painter.input_y, ghost, painter.colors.ghost, text_right);
                }
            }

            if (result.arg_index == 0uz) {
                if (not result.matches.empty()) {
                    draw_command_hints(painter, suggestions);
                }
            } else {
                draw_argument_hints(painter, suggestions);
            }
        }

        void frame() {
            if (clear_pending.exchange(false, std::memory_order_acquire)) {
                clear_state();
            }

            const auto& io = ImGui::GetIO();

            if (not is_open) {
                if (not input::take(toggle)) {
                    return;
                }

                toggle_console();

                if (io.KeyShift) {
                    output_visible = true;
                }
            } else if (input::pressed(toggle)) {
                if (io.KeyShift) {
                    output_visible = not output_visible;
                } else {
                    toggle_console();
                    std::ignore = input::take(toggle);

                    return;
                }
            } else if (input::pressed(input::cancel)) {
                toggle_console();
                std::ignore = input::take(toggle);

                return;
            } else {
                handle_input();
            }

            input::take_everything();

            if (io.DisplaySize.x <= 0.0f or io.DisplaySize.y <= 0.0f) {
                return;
            }

            const auto scale = io.DisplaySize.y / theme::reference_height;
            const Canvas canvas{
                .list = ImGui::GetForegroundDrawList(),
                .scale = scale,
            };
            const auto virtual_size = io.DisplaySize / scale;
            const ImVec2 screen_min{6.0f, 6.0f};
            const ImVec2 screen_max{virtual_size.x - 6.0f, virtual_size.y - 6.0f};

            visible_line_count = static_cast<int>(
                ((screen_max.y - screen_min.y) - (font_size * 2.0f) - 24.0f) / font_size
            );

            Painter painter{
                .canvas = canvas,
                .screen_min = screen_min,
                .screen_max = screen_max,
                .font_height = font_size,
                .input_x = screen_min.x + 6.0f,
                .input_y = screen_min.y + 6.0f,
                .colors = commands.colors ? commands.colors() : Colors{},
            };

            if (output_visible) {
                draw_output_window(painter);
            }

            draw_input(painter);
        }
    };

    Console::Console(Commands commands, const input::Key toggle)
        : state_{std::make_unique<State>(std::move(commands), toggle)} {}

    Console::~Console() = default;

    void Console::frame() {
        state_->frame();
    }

    void Console::clear() {
        log::clear();
        state_->clear_pending.store(true, std::memory_order_release);
    }

    bool Console::open() const {
        return state_->is_open;
    }
}
