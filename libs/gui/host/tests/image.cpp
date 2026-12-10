#include <cstddef>
#include <cstdint>
#include <cstring>
#include <ranges>
#include <string_view>
#include <vector>

#include "core/files.hpp"
#include "gui/host/image.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        // A file header of 14 bytes and an info header of 40, which holds the width and the height at 4 and 8.
        constexpr auto headers = 54uz;
        constexpr auto width_at = 18uz;
        constexpr auto height_at = 22uz;

        [[nodiscard]] std::int32_t number_at(const std::string_view bytes, const std::size_t offset) {
            std::int32_t number{};
            std::memcpy(&number, bytes.data() + offset, sizeof(number));

            return number;
        }

        struct Bitmap : testing::Suite<Bitmap> {
            static void rows_are_saved_bottom_up_as_blue_green_red_and_padded_to_four_bytes() {
                const gui::host::Image image{
                    .width = 3uz,
                    .height = 2uz,
                    .pixels = {
                        {1, 2, 3, 255},
                        {4, 5, 6, 255},
                        {7, 8, 9, 255},
                        {10, 11, 12, 255},
                        {13, 14, 15, 255},
                        {16, 17, 18, 255},
                    },
                };
                const std::vector<std::uint8_t> rows{
                    12, 11, 10, 15, 14, 13, 18, 17, 16, 0, 0, 0,
                    3, 2, 1, 6, 5, 4, 9, 8, 7, 0, 0, 0,
                };

                gui::host::save_bmp(image, files::root() / "shot.bmp");

                const auto saved = files::read("shot.bmp").value();
                const std::vector<std::uint8_t> stored{std::from_range, std::string_view{saved}.substr(headers)};

                testing::expect(saved.starts_with("BM"), "a bitmap");
                testing::expect_equal(number_at(saved, width_at), 3);
                testing::expect_equal(number_at(saved, height_at), 2);
                testing::expect_equal(stored, rows);
            }
        };
    }
}
