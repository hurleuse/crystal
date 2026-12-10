#include <array>
#include <imgui.h>
#include <utility>

#include "core/bytes.hpp"
#include "core/text.hpp"
#include "game/dvar.hpp"
#include "game/game.hpp"
#include "gui/canvas.hpp"
#include "memory/patch.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        constexpr ImVec2 margin{8.0f, 6.0f};

        constexpr auto layers = std::to_array<std::pair<ImVec2, ImVec4>>({
            {{1.0f, 1.0f}, gui::theme::grey(0.0f)},
            {{0.0f, 0.0f}, gui::theme::accent},
        });

        struct FrameRate : Component<FrameRate> {
            struct Dvars {
                static void com_maxfps(dvar::Definition<dvar::Type::integer>& cap) {
                    cap.flags = with_flags<dvar::Flags::archive>(cap.flags);
                    cap.value = 60;
                    cap.limits.max = 1000;
                }
            };

            static void post_unpack() {
                memory::skip(game::scr_update_screen_frontend_throttle);
            }

            static void draw() {
                const auto& [self, style] = settings<Settings::Self, gui::menu::Style>();

                if (not self.draw_fps) {
                    return;
                }

                const auto& io = ImGui::GetIO();
                const auto canvas = gui::Canvas::screen();
                const ImVec2 corner{io.DisplaySize.x / canvas.scale - margin.x, margin.y};
                std::array<char, 16> buffer{};
                const auto rate = format_into(buffer, "{:.0f}", io.Framerate);

                for (const auto& [offset, color] : layers) {
                    const gui::Label label{
                        .font = style.font,
                        .size = gui::theme::font_size,
                        .color = color,
                    };

                    canvas.text(corner + offset, rate, label, {1.0f, 0.0f});
                }
            }
        };
    }
}
