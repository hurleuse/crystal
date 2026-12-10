#pragma once

#include <cstddef>
#include <imgui.h>
#include <meta>
#include <string_view>

namespace crystal::gui {
    namespace theme {
        struct Installed {
            const char* file;

            consteval Installed(const std::string_view name) : file{std::define_static_string(name)} {}
        };
    }

    enum class Font : std::size_t {
        consolas [[=theme::Installed{"consola.ttf"}]],
        segoe [[=theme::Installed{"seguisb.ttf"}]],
        geist,
        geist_mono,
        google_sans,
        google_sans_code,
    };
}

namespace crystal::gui::theme {
    inline constexpr ImVec4 text{0.92f, 0.92f, 0.92f, 1.00f};
    inline constexpr ImVec4 muted{0.58f, 0.58f, 0.58f, 1.00f};
    inline constexpr ImVec4 accent{1.00f, 0.76f, 0.25f, 1.00f};
    inline constexpr ImVec4 surface{0.04f, 0.04f, 0.05f, 0.88f};
    inline constexpr ImVec4 border{1.00f, 1.00f, 1.00f, 0.12f};
    inline constexpr ImVec4 highlight{1.00f, 1.00f, 1.00f, 0.14f};
    inline constexpr ImVec4 red{1.00f, 0.36f, 0.36f, 1.00f};
    inline constexpr ImVec4 yellow{1.00f, 0.90f, 0.35f, 1.00f};

    inline constexpr auto font_size = 18.0f;
    inline constexpr auto reference_height = 1080.0f;

    [[nodiscard]] constexpr ImVec4 grey(const float level, const float alpha = 1.0f) {
        return {level, level, level, alpha};
    }

    [[nodiscard]] ImFont* face(Font font);
    void apply();
}
