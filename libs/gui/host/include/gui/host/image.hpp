#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace crystal::gui::host {
    struct Pixel {
        std::uint8_t red;
        std::uint8_t green;
        std::uint8_t blue;
        std::uint8_t alpha;

        bool operator==(const Pixel&) const = default;
    };

    // What a surface holds, top row first.
    struct Image {
        std::size_t width;
        std::size_t height;
        std::vector<Pixel> pixels;

        [[nodiscard]] const Pixel& at(const std::size_t x, const std::size_t y) const {
            return pixels[y * width + x];
        }
    };

    void save_bmp(const Image& image, const std::filesystem::path& file);
}
