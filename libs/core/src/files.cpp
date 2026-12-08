#include <fstream>

namespace crystal::files {
    namespace {
        std::optional<std::string_view> built_in(const std::filesystem::path& relative) {
            const auto found = std::ranges::find(embedded, relative.generic_string(), &Embedded::path);

            return found != embedded.end() ? std::optional{found->text} : std::nullopt;
        }
    }

    void save(const std::filesystem::path& file, const std::string_view bytes) {
        auto staged = file;
        staged += ".tmp";
        std::error_code failed{};

        // A folder that cannot be made shows as a file that cannot be opened.
        std::filesystem::create_directories(file.parent_path(), failed);
        std::ofstream stream{staged, std::ios::binary};
        stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        stream.close();
        failed.clear();

        if (not stream.fail()) {
            std::filesystem::rename(staged, file, failed);
        }

        if (stream.fail() or failed) {
            panic("cannot write {}", narrow(file.native()));
        }
    }

    const std::filesystem::path& root() {
        static const auto folder = [] {
            auto path = Module::self().path();
            path.replace_extension();

            return path;
        }();

        return folder;
    }

    bool exists(const std::filesystem::path& relative) {
        return std::filesystem::is_regular_file(root() / relative) or built_in(relative).has_value();
    }

    std::optional<std::string> read(const std::filesystem::path& relative) {
        if (std::ifstream file{root() / relative, std::ios::binary}) {
            return std::string{std::istreambuf_iterator{file}, {}};
        }

        return built_in(relative).transform([](const std::string_view text) {
            return std::string{text};
        });
    }

    void write(const std::filesystem::path& relative, const std::string_view text) {
        save(root() / relative, text);
    }

    std::set<std::string> listed(const std::filesystem::path& directory) {
        std::error_code missing{};

        const auto on_disk = std::filesystem::directory_iterator{root() / directory, missing}
            | std::views::filter([](const std::filesystem::directory_entry& entry) {
                return entry.is_regular_file();
            })
            | std::views::transform([&](const std::filesystem::directory_entry& entry) {
                return (directory / entry.path().filename()).generic_string();
            });

        const auto built_in_here = embedded
            | std::views::filter([&](const Embedded& file) {
                return std::filesystem::path{file.path}.parent_path() == directory;
            })
            | std::views::transform([](const Embedded& file) {
                return std::string{file.path};
            });

        return std::views::concat(on_disk, built_in_here) | std::ranges::to<std::set>();
    }
}
