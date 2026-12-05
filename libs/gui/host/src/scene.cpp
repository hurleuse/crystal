#include "gui/canvas.hpp"
#include "gui/host/scene.hpp"

namespace crystal::gui::host {
    namespace {
        const auto names = std::to_array<std::string>({
            "glass_clear",
            "glass_frosted",
            "glass_tinted",
            "shadow_soft",
            "shadow_hard",
            "outline",
        });

        [[nodiscard]] std::vector<std::string> matching(const std::string_view word) {
            return names
                | std::views::filter([word](const std::string& name) {
                    return icontains(name, word);
                })
                | std::ranges::to<std::vector>();
        }

        [[nodiscard]] std::vector<std::string> described(const std::string_view name) {
            return {decimal(name.size()), "letters"};
        }

        void paint_backdrop(const Backdrop& backdrop, const input::Binding& toggle) {
            const auto& [speed, shapes, text] = backdrop;
            const auto canvas = Canvas::screen();
            const auto size = ImGui::GetIO().DisplaySize / canvas.scale;
            const auto time = static_cast<float>(ImGui::GetTime()) * speed;
            auto& list = *canvas.list;

            list.AddRectFilledMultiColor(
                {},
                ImGui::GetIO().DisplaySize,
                canvas.packed({0.10f, 0.16f, 0.30f, 1.0f}),
                canvas.packed({0.32f, 0.12f, 0.30f, 1.0f}),
                canvas.packed({0.05f, 0.24f, 0.22f, 1.0f}),
                canvas.packed({0.02f, 0.03f, 0.06f, 1.0f})
            );

            for (const auto index : std::views::iota(0, shapes)) {
                const auto step = static_cast<float>(index);
                const auto drift = std::fmod(step * 0.137f + time * 0.03f * (1.0f + std::fmod(step, 3.0f)), 1.0f);
                const ImVec2 position{size.x * drift, size.y * std::fmod(step * 0.31f, 1.0f)};
                const auto side = 40.0f + 30.0f * std::fmod(step, 4.0f);
                const ImVec4 color{0.5f + 0.5f * std::sin(step), 0.5f + 0.5f * std::sin(step * 2.1f), 0.9f, 0.85f};

                canvas.fill({{position, {side * 2.0f, side}}, side / 4.0f}, color);
                canvas.outline({{position, {side * 2.0f, side}}, side / 4.0f}, theme::grey(1.0f));
            }

            if (text) {
                constexpr std::string_view line{"The quick brown fox jumps over the lazy dog  0123456789  "};
                const Label label{Font::geist_mono, 22.0f, theme::grey(1.0f, 0.8f)};

                for (auto y = 20.0f; y < size.y; y += 60.0f) {
                    canvas.text({std::fmod(y * 3.0f, 200.0f) - 200.0f, y}, formatted("{0}{0}{0}{0}", line), label);
                }
            }

            const auto hint = formatted("{}  opens the menu", input::described(toggle));
            const Label label{Font::geist, 20.0f, theme::accent};
            const ImVec2 plate{canvas.extent(hint, label.font, label.size).x + 24.0f, 40.0f};

            canvas.fill({{{12.0f, size.y - 52.0f}, plate}, 8.0f}, theme::surface);
            canvas.text({24.0f, size.y - 32.0f}, hint, label, {0.0f, 0.5f});
        }
    }

    Scene::Scene(config::Live<Settings>& settings)
        : settings_{settings}, menu_{std::bind_front(&Scene::root, this)}, console_{{
            .matching = matching,
            .described = described,
            .run = [this](const std::string_view line) {
                menu_.toast(formatted("Entered {}", line));
            },
        }} {}

    menu::Page Scene::root() {
        return {
            "Host",
            {
                menu::submenu("Controls", [this] {
                    return menu::rows<Samples>(settings_);
                }),
                menu::submenu("Style", [this] {
                    return menu::rows<menu::Style>(settings_);
                }),
                menu::submenu("Menu Keys", [this] {
                    return menu::rows<menu::Controls>(settings_);
                }),
                menu::submenu("Backdrop", [this] {
                    return menu::rows<Backdrop>(settings_);
                }),
                menu::submenu("Names", [this] {
                    return menu::prefix_tree(names | std::ranges::to<std::vector>(), [this](const std::string& name) {
                        menu_.toast(formatted("Picked {}", name));
                    });
                }),
                {"Frame", menu::Readout{[] {
                    return decimal(ImGui::GetFrameCount());
                }}},
                {"Toast", menu::Action{[this] {
                    menu_.toast("A toast, for three seconds");
                }}},
                {"Reset Style", menu::Action{[this] {
                    settings_.edit([](menu::Style& style) {
                        style = {};
                    });
                }}},
            },
        };
    }

    void Scene::frame() {
        const auto& [style, controls, backdrop] = settings_.view<menu::Style, menu::Controls, Backdrop>();

        paint_backdrop(backdrop, controls.toggle);
        menu_.frame(controls, style);
        console_.frame();
    }
}
