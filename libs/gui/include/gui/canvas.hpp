#pragma once

#include <concepts>
#include <imgui.h>
#include <span>
#include <string_view>

#include "gui/theme.hpp"

namespace crystal::gui {
    struct Rect {
        ImVec2 position;
        ImVec2 size;
    };

    struct Rounded {
        Rect area;
        float radius;

        [[nodiscard]] Rounded grown(const float amount) const {
            const ImVec2 margin{amount, amount};

            return {
                .area = {
                    .position = area.position - margin,
                    .size = area.size + margin * 2.0f,
                },
                .radius = radius + amount,
            };
        }
    };

    inline constexpr Rounded nowhere{
        .area = {
            .position = {-1.0e6f, -1.0e6f},
            .size = {},
        },
        .radius = 0.0f,
    };

    struct Finish {
        ImVec4 tint;
        float sheen;
    };

    struct Shadow {
        ImVec2 offset;
        float blur;
        float opacity;
    };

    struct Label {
        Font font;
        float size;
        ImVec4 color;
    };

    struct Canvas {
        ImDrawList* list;
        ImVec2 origin{};
        ImVec2 drift{};
        float scale;
        float alpha = 1.0f;

        [[nodiscard]] static Canvas screen();

        [[nodiscard]] Canvas moved(const ImVec2 offset) const {
            auto canvas = *this;
            canvas.origin += offset * scale;

            return canvas;
        }

        [[nodiscard]] Canvas drifted(const ImVec2 offset) const {
            auto canvas = *this;
            canvas.drift += offset * scale;

            return canvas;
        }

        [[nodiscard]] Canvas scaled(const float factor) const {
            auto canvas = *this;
            canvas.scale *= factor;

            return canvas;
        }

        [[nodiscard]] Canvas faded(const float factor) const {
            auto canvas = *this;
            canvas.alpha *= factor;

            return canvas;
        }

        [[nodiscard]] ImVec2 point(const ImVec2 position) const {
            return origin + drift + position * scale;
        }

        [[nodiscard]] ImU32 packed(const ImVec4& color) const;

        void fill(const Rounded& shape, const ImVec4& color) const;
        void outline(const Rounded& shape, const ImVec4& color) const;

        void clipped(const Rect& area, const std::invocable auto& paint) const {
            const auto& [position, size] = area;

            list->PushClipRect(point(position), point(position + size), true);
            paint();
            list->PopClipRect();
        }

        void capture() const;

        void shadow(const Rounded& shape, const Shadow& cast, const Rounded& cut = nowhere) const;
        void glass(const Rounded& shape, const Finish& finish, const Rounded& cut = nowhere) const;

        void stroke(std::span<const ImVec2> points, const ImVec4& color, float width) const;
        [[nodiscard]] ImVec2 extent(std::string_view line, Font font, float size) const;
        void text(ImVec2 anchor, std::string_view line, const Label& label, ImVec2 alignment = {}) const;
    };
}
