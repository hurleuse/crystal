#include <filesystem>
#include <ranges>
#include <string>
#include <windows.h>

#include "core/files.hpp"
#include "gui/host/image.hpp"

namespace crystal::gui::host {
    void save_bmp(const Image& image, const std::filesystem::path& file) {
        const auto& [width, height, pixels] = image;
        constexpr auto channels = 3uz;
        const auto padding = (4uz - width * channels % 4uz) % 4uz;
        const auto headers = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
        const auto size = headers + (width * channels + padding) * height;

        BITMAPFILEHEADER file_header{};
        file_header.bfType = 0x4D42;
        file_header.bfSize = static_cast<DWORD>(size);
        file_header.bfOffBits = static_cast<DWORD>(headers);

        BITMAPINFOHEADER info_header{};
        info_header.biSize = sizeof(BITMAPINFOHEADER);
        info_header.biWidth = static_cast<LONG>(width);
        info_header.biHeight = static_cast<LONG>(height);
        info_header.biPlanes = 1;
        info_header.biBitCount = 24;

        std::string bytes{};
        bytes.reserve(size);
        bytes.append(reinterpret_cast<const char*>(&file_header), sizeof(file_header));
        bytes.append(reinterpret_cast<const char*>(&info_header), sizeof(info_header));

        for (const auto row : std::views::iota(0uz, height) | std::views::reverse) {
            for (const auto column : std::views::iota(0uz, width)) {
                const auto& [red, green, blue, alpha] = image.at(column, row);

                bytes.append({static_cast<char>(blue), static_cast<char>(green), static_cast<char>(red)});
            }

            bytes.append(padding, '\0');
        }

        files::save(file, bytes);
    }
}
