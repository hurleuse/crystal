#pragma once

#include <glaze/json.hpp>
#include <imgui.h>
#include <string>
#include <string_view>

#include "gui/input.hpp"

template<>
struct glz::from<glz::JSON, ImGuiKey> {
    template<auto Options>
    static void op(ImGuiKey& key, glz::is_context auto&& context, auto&& iterator, auto&& end) {
        std::string name{};
        glz::parse<glz::JSON>::op<Options>(name, context, iterator, end);

        if (const auto named = crystal::gui::input::key_named(name)) {
            key = *named;
        } else if (context.error == glz::error_code::none) {
            context.error = glz::error_code::unexpected_enum;
        }
    }
};

template<>
struct glz::to<glz::JSON, ImGuiKey> {
    template<auto Options>
    static void op(const ImGuiKey key, glz::is_context auto&& context, auto&& buffer, auto&& index) {
        glz::serialize<glz::JSON>::op<Options>(std::string_view{ImGui::GetKeyName(key)}, context, buffer, index);
    }
};
