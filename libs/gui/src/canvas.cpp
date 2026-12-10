#include <algorithm>
#include <cmath>
#include <cstring>
#include <imgui.h>
#include <limits>
#include <span>
#include <string_view>

#include "core/scoped_value.hpp"
#include "current.hpp"
#include "gui/canvas.hpp"

namespace crystal::gui {
    namespace {
        constexpr auto shadow_reach = 3.0f;

        [[nodiscard]] effects::Box boxed(const Canvas& canvas, const Rounded& shape, const ImVec2 offset = {}) {
            const auto& [area, radius] = shape;
            const auto& [position, size] = area;
            const auto half_size = size * (canvas.scale / 2.0f);

            return {
                .center = canvas.point(position + offset) + half_size,
                .half_size = half_size,
                .radius = std::min({radius, size.x / 2.0f, size.y / 2.0f}) * canvas.scale,
            };
        }

        [[nodiscard]] bool has_effects() {
            return current.backend->capabilities().effects;
        }

        void capture(const ImDrawList*, const ImDrawCmd*) {
            current.backend->capture();
        }

        void apply(const ImDrawList*, const ImDrawCmd* const command) {
            effects::Effect effect{};
            std::memcpy(&effect, command->UserCallbackData, sizeof(effect));

            current.backend->apply(effect);
        }

        void draw(ImDrawList& list, effects::Effect& effect, const effects::Box& box, const ImVec2 margin) {
            const auto span = box.half_size + margin;

            list.AddCallback(apply, &effect, sizeof(effect));
            list.AddRectFilled(box.center - span, box.center + span, IM_COL32_WHITE);
            list.AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState, nullptr);
        }

        [[nodiscard]] float advance(const std::string_view part, const Font font, const float pixels) {
            if (part.empty()) {
                return 0.0f;
            }

            constexpr auto unbounded = std::numeric_limits<float>::max();

            return theme::face(font)->CalcTextSizeA(pixels, unbounded, 0.0f, part.data(), part.data() + part.size()).x;
        }
    }

    Canvas Canvas::screen() {
        return {
            .list = ImGui::GetBackgroundDrawList(),
            .scale = ImGui::GetIO().DisplaySize.y / theme::reference_height,
        };
    }

    ImU32 Canvas::packed(const ImVec4& color) const {
        return ImGui::ColorConvertFloat4ToU32({color.x, color.y, color.z, color.w * alpha});
    }

    void Canvas::fill(const Rounded& shape, const ImVec4& color) const {
        const auto& [area, radius] = shape;
        const auto& [position, size] = area;

        list->AddRectFilled(point(position), point(position + size), packed(color), radius * scale);
    }

    void Canvas::outline(const Rounded& shape, const ImVec4& color) const {
        const auto& [area, radius] = shape;
        const auto& [position, size] = area;

        list->AddRect(point(position), point(position + size), packed(color), radius * scale, ImDrawFlags_None, scale);
    }

    void Canvas::capture() const {
        if (has_effects()) {
            list->AddCallback(gui::capture, nullptr);
            list->AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState, nullptr);
        }
    }

    void Canvas::shadow(const Rounded& shape, const Shadow& cast, const Rounded& cut) const {
        if (not has_effects()) {
            return;
        }

        const auto& [offset, blur, opacity] = cast;
        const auto box = boxed(*this, shape, offset);

        effects::Effect effect{effects::Shadow{
            .color = theme::grey(0.0f, opacity * alpha),
            .box = box,
            .sigma = blur * scale,
            .cut = boxed(*this, cut, offset),
        }};

        draw(*list, effect, box, ImVec2{blur, blur} * (shadow_reach * scale));
    }

    void Canvas::glass(const Rounded& shape, const Finish& finish, const Rounded& cut) const {
        const auto& [tint, sheen] = finish;

        if (not has_effects()) {
            return fill(shape, tint);
        }

        const auto box = boxed(*this, shape);

        effects::Effect effect{effects::Glass{
            .tint = tint,
            .box = box,
            .bevel = 12.0f * scale,
            .refraction = 10.0f * scale,
            .opacity = alpha,
            .viewport = ImGui::GetIO().DisplaySize,
            .cut = boxed(*this, cut),
            .sheen = sheen,
        }};

        draw(*list, effect, box, {1.0f, 1.0f});
    }

    void Canvas::stroke(const std::span<const ImVec2> points, const ImVec4& color, const float width) const {
        for (const auto& position : points) {
            list->PathLineTo(point(position));
        }

        list->PathStroke(packed(color), width * scale);
    }

    ImVec2 Canvas::extent(const std::string_view line, const Font font, const float size) const {
        float width{};
        const auto pixels = size * scale;

        current.markup(line, [&](const Run& run) {
            width += advance(run.text, font, pixels);
        });

        return {width / scale, size};
    }

    void Canvas::text(
        const ImVec2 anchor,
        const std::string_view line,
        const Label& label,
        const ImVec2 alignment
    ) const {
        const auto& [font, size, color] = label;
        const auto pixels = size * scale;
        const auto offset = alignment.x != 0.0f or alignment.y != 0.0f
            ? extent(line, font, size) * alignment
            : ImVec2{};
        const auto rest = origin + (anchor - offset) * scale;
        const ScopedValue _{list->Flags, list->Flags | ImDrawFlags_TextNoPixelSnap};
        auto pen = ImVec2{std::round(rest.x), std::round(rest.y)} + drift;
        auto* const face = theme::face(font);

        current.markup(line, [&](const Run& run) {
            const auto& [own, part] = run;
            if (part.empty()) {
                return;
            }

            list->AddText(face, pixels, pen, packed(own.value_or(color)), part.data(), part.data() + part.size());
            pen.x += advance(part, font, pixels);
        });
    }
}
