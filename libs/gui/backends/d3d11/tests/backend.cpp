#include <algorithm>
#include <cstddef>
#include <d3d11.h>
#include <functional>
#include <ranges>
#include <windows.h>

#include "core/error.hpp"
#include "gui/canvas.hpp"
#include "gui/host/d3d11.hpp"
#include "gui/host/window.hpp"
#include "gui/overlay.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        using gui::Canvas;
        using gui::host::Image;

        constexpr auto width = 640;
        constexpr auto height = 360;
        constexpr auto white = gui::theme::grey(1.0f);
        constexpr gui::Rounded everywhere{{{}, {1920.0f, 1080.0f}}, 0.0f};

        // A hidden window drawn by the software rasterizer, so the pixels are the same on every machine. The canvas
        // is 1920 by 1080 units over 640 by 360 pixels: three units to a pixel.
        struct Rig {
            gui::Context context{};
            gui::host::Window window{L"gui_d3d11_tests", width, height, false};
            gui::host::Direct3D11 surface{window.handle(), true};

            [[nodiscard]] Image painted(const std::function_ref<void(const Canvas&)> paint) {
                auto frame = window.frame();
                frame.focused = true;
                frame.step = 1.0f / 60.0f;

                surface.begin(gui::theme::grey(0.0f));

                context.present(surface.backend(), frame, [&] {
                    paint(Canvas::screen());
                });

                return surface.pixels();
            }
        };

        [[nodiscard]] int light(const Image& image, const std::size_t x, const std::size_t y) {
            const auto& [red, green, blue, alpha] = image.at(x, y);

            return (red + green + blue) / 3;
        }

        [[nodiscard]] int contrast(const Image& image, const std::size_t y) {
            const auto [darkest, lightest] = std::ranges::minmax(
                std::views::iota(280uz, 360uz) | std::views::transform([&](const std::size_t x) {
                    return light(image, x, y);
                })
            );

            return lightest - darkest;
        }

        void paint_stripes(const Canvas& canvas) {
            for (auto column_x = 0; column_x < 1920; column_x += 48) {
                const auto x = static_cast<float>(column_x);
                canvas.fill({{{x, 0.0f}, {24.0f, 1080.0f}}, 0.0f}, white);
            }
        }

        struct Direct3D11 : testing::Suite<Direct3D11> {
            [[=testing::Panics{"has no swap chain to render to"}]] static void a_backend_that_was_given_no_target_panics() {
                Rig rig{};
                const gui::Frame frame{
                    .size = {static_cast<float>(width), static_cast<float>(height)},
                    .cursor = {},
                    .focused = true,
                };

                rig.context.present(rig.surface.backend(), frame, [] {});
            }

            static void a_shape_is_drawn_where_the_canvas_puts_it() {
                Rig rig{};

                const auto image = rig.painted([](const Canvas& canvas) {
                    canvas.fill({{{300.0f, 300.0f}, {300.0f, 300.0f}}, 0.0f}, white);
                });

                testing::expect_equal(image.width, 640uz);
                testing::expect_equal(image.height, 360uz);
                testing::expect_equal(light(image, 150uz, 150uz), 255);
                testing::expect_equal(light(image, 50uz, 50uz), 0);
                testing::expect_equal(light(image, 250uz, 150uz), 0);
            }

            static void glass_blurs_what_was_captured_behind_it() {
                Rig rig{};

                const auto image = rig.painted([](const Canvas& canvas) {
                    paint_stripes(canvas);
                    canvas.capture();
                    canvas.glass({{{600.0f, 300.0f}, {720.0f, 480.0f}}, 24.0f}, {gui::theme::grey(0.5f, 0.0f), 0.0f});
                });

                testing::expect_equal(contrast(image, 50uz), 255);
                testing::expect(contrast(image, 180uz) < 64, "stripes blurred together under the glass");
            }

            static void a_shadow_is_darkest_under_its_shape_and_gone_far_from_it() {
                Rig rig{};

                const auto image = rig.painted([](const Canvas& canvas) {
                    canvas.fill(everywhere, white);
                    canvas.shadow({{{600.0f, 300.0f}, {300.0f, 300.0f}}, 0.0f}, {{}, 30.0f, 1.0f});
                });

                const auto under = light(image, 250uz, 150uz);
                const auto beside = light(image, 304uz, 150uz);
                const auto distant = light(image, 20uz, 20uz);

                testing::expect(under < 40, "nearly black under the shape");
                testing::expect(under < beside and beside < distant, "fading beside the shape");
                testing::expect_equal(distant, 255);
            }

            static void the_state_the_host_set_is_there_after_a_frame() {
                Rig rig{};
                auto& context = rig.surface.context();
                D3D11_PRIMITIVE_TOPOLOGY topology{};

                context.IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

                const auto image = rig.painted([](const Canvas& canvas) {
                    paint_stripes(canvas);
                    canvas.capture();
                    canvas.glass({{{600.0f, 300.0f}, {720.0f, 480.0f}}, 24.0f}, {gui::theme::grey(0.5f, 0.0f), 0.0f});
                });

                context.IAGetPrimitiveTopology(&topology);

                testing::expect(topology == D3D11_PRIMITIVE_TOPOLOGY_LINELIST, "the host's topology");
                testing::expect_equal(image.width, 640uz);
            }

            static void text_is_drawn_after_frames_that_drew_nothing() {
                Rig rig{};

                for (auto idle = 0; idle < 3; ++idle) {
                    testing::expect_equal(light(rig.painted([](const Canvas&) {}), 150uz, 150uz), 0);
                }

                const auto image = rig.painted([](const Canvas& canvas) {
                    canvas.text({300.0f, 300.0f}, "MMMM", {gui::Font::geist, 240.0f, white});
                });

                const auto lit = std::ranges::count_if(std::views::iota(100uz, 300uz), [&](const std::size_t x) {
                    return light(image, x, 140uz) > 128;
                });

                testing::expect(lit > 20, "the text's pixels");
            }

            static void every_frame_of_a_resized_window_fills_it() {
                Rig rig{};
                const auto fill = [](const Canvas& canvas) {
                    canvas.fill(everywhere, white);
                };
                const auto before = rig.painted(fill);
                testing::expect_equal(light(before, before.width - 2uz, before.height - 2uz), 255);

                checked<LastError>(
                    ::SetWindowPos,
                    rig.window.handle(),
                    nullptr,
                    0,
                    0,
                    800,
                    600,
                    SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE
                );
                const auto image = rig.painted(fill);

                RECT client{};
                ::GetClientRect(rig.window.handle(), &client);

                testing::expect_equal(image.width, static_cast<std::size_t>(client.right));
                testing::expect_equal(image.height, static_cast<std::size_t>(client.bottom));
                testing::expect(image.width > before.width and image.height > before.height, "a larger back buffer");
                testing::expect_equal(light(image, image.width - 2uz, image.height - 2uz), 255);
            }
        };
    }
}
