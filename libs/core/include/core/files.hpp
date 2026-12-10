#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>

namespace crystal::files {
    // Writes a file whole, at any path: what was there stays until the new bytes are on disk, and the folders that
    // lead to it are made. Panics when it cannot.
    void save(const std::filesystem::path& file, std::string_view bytes);

    struct Embedded {
        std::string_view path;
        std::string_view text;
    };

    // The files built into the executable: crystal_executable (cmake/crystal.cmake) defines this from an EMBED folder.
    extern const std::span<const Embedded> embedded;

    // The executable's data folder, next to it and named after it. Every path below is relative to it, and a file in
    // it stands in for the embedded file of the same path.
    [[nodiscard]] const std::filesystem::path& root();

    [[nodiscard]] bool exists(const std::filesystem::path& relative);
    [[nodiscard]] std::optional<std::string> read(const std::filesystem::path& relative);
    void write(const std::filesystem::path& relative, std::string_view text);

    // The files directly in a folder, in the data folder or embedded, by their relative paths.
    [[nodiscard]] std::set<std::string> listed(const std::filesystem::path& directory);
}
