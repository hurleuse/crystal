#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <imgui.h>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/cstring_view.hpp"
#include "gui/input.hpp"

namespace crystal::gui {
    class Console {
    public:
        enum class MatchKind {
            command,
            dvar,
            argument,
        };

        struct Match {
            std::string name;
            std::string value{};
            std::string detail{};
            MatchKind kind{};
        };

        struct DvarInfo {
            std::string name;
            std::string value;
            std::string reset;
            std::string description;
            std::string domain;
            bool enumeration{};
        };

        struct Context {
            std::string command;
            std::vector<std::string> args;
            std::size_t arg_index{};
        };

        struct Colors {
            ImVec4 input_box{0.20f, 0.20f, 0.20f, 0.90f};
            ImVec4 input_hint_box{0.30f, 0.30f, 0.30f, 1.00f};
            ImVec4 output_bar{0.50f, 0.50f, 0.50f, 0.60f};
            ImVec4 output_slider{1.00f, 1.00f, 1.00f, 1.00f};
            ImVec4 output_window{0.25f, 0.25f, 0.25f, 0.85f};
            ImVec4 dvar_match{1.00f, 1.00f, 0.80f, 1.00f};
            ImVec4 dvar_value{1.00f, 1.00f, 0.80f, 1.00f};
            ImVec4 dvar_inactive_value{0.80f, 0.80f, 0.80f, 1.00f};
            ImVec4 cmd_match{0.80f, 0.80f, 1.00f, 1.00f};
            ImVec4 ghost{0.50f, 0.50f, 0.50f, 1.00f};
            ImVec4 selected{1.00f, 0.80f, 0.30f, 1.00f};
        };

        struct Commands {
            std::string prompt{"Crystal>"};
            std::string branding{"Crystal "};
            std::function<std::vector<Match>()> entries;
            std::function<std::vector<Match>(const Context& context)> arguments{};
            std::function<bool(std::string_view command, std::size_t arg_index)> show_argument_list{};
            std::function<std::optional<DvarInfo>(CStringView name)> dvar_info{};
            std::function<std::optional<std::string>(CStringView name)> command_name{};
            std::function<bool(std::string_view command, std::size_t arg_index)> append_space{};
            std::function<std::uint32_t()> generation{};
            std::function<Colors()> colors{};
            std::function<void(CStringView line)> run;
        };

        explicit Console(Commands commands, input::Key toggle = ImGuiKey_GraveAccent);
        Console(const Console&) = delete;
        Console& operator=(const Console&) = delete;
        ~Console();

        void frame();
        void clear();
        [[nodiscard]] bool open() const;

    private:
        struct State;

        std::unique_ptr<State> state_;
    };
}
