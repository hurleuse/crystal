#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <format>
#include <optional>
#include <ranges>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>
#include <windows.h>

#include "core/error.hpp"
#include "core/files.hpp"
#include "core/module.hpp"
#include "core/ranges.hpp"
#include "core/scope.hpp"
#include "core/text.hpp"

namespace crystal::files {
    namespace {
        constexpr auto chunk_size = 64u * 1024u;

        struct CloseFile {
            void operator()(const HANDLE file) const noexcept {
                ::CloseHandle(file);
            }
        };

        DWORD publish(const HANDLE handle, const std::filesystem::path& absolute) {
            const auto& name = absolute.native();
            const auto name_bytes = (name.size() + 1uz) * sizeof(wchar_t);
            constexpr auto name_offset = offsetof(FILE_RENAME_INFO, FileName);
            FILE_RENAME_INFO info{};
            info.Flags = FILE_RENAME_FLAG_REPLACE_IF_EXISTS | FILE_RENAME_FLAG_POSIX_SEMANTICS;
            info.FileNameLength = static_cast<DWORD>(name_bytes - sizeof(wchar_t));

            std::vector<std::byte> buffer(std::max(sizeof(info), name_offset + name_bytes));
            std::memcpy(buffer.data(), &info, sizeof(info));
            std::memcpy(buffer.data() + name_offset, name.c_str(), name_bytes);

            if (::SetFileInformationByHandle(handle, FileRenameInfoEx, buffer.data(), static_cast<DWORD>(buffer.size()))) {
                return ERROR_SUCCESS;
            }

            return ::GetLastError();
        }

        std::optional<std::string_view> built_in(const std::filesystem::path& relative) {
            const auto found = std::ranges::find(embedded, relative.lexically_normal().generic_string(), &Embedded::path);

            return found != embedded.end() ? std::optional{found->text} : std::nullopt;
        }
    }

    void save(const std::filesystem::path& file, const std::string_view bytes) {
        std::error_code error{};
        const auto absolute = std::filesystem::absolute(file, error);
        if (error) {
            panic("cannot write {}: {}", narrow(file.native()), error.message());
        }

        const auto parent = absolute.parent_path();
        std::filesystem::create_directories(parent, error);
        if (error) {
            panic("cannot write {}: {}", narrow(file.native()), error.message());
        }

        static std::atomic<std::uint64_t> sequence{};
        std::filesystem::path staged{};
        HANDLE handle{};
        while (true) {
            const auto serial = sequence.fetch_add(1u, std::memory_order_relaxed);
            staged = parent / std::format(".crystal-{}-{}.tmp", ::GetCurrentProcessId(), serial);
            if (::CompareStringOrdinal(staged.c_str(), -1, absolute.c_str(), -1, TRUE) == CSTR_EQUAL) {
                continue;
            }

            handle = ::CreateFileW(
                staged.c_str(),
                GENERIC_WRITE | DELETE,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                nullptr,
                CREATE_NEW,
                FILE_ATTRIBUTE_NORMAL,
                nullptr
            );
            if (handle != INVALID_HANDLE_VALUE) {
                break;
            }

            const auto reason = ::GetLastError();
            if (reason != ERROR_FILE_EXISTS) {
                panic("cannot write {}: {}", narrow(file.native()), system_message(reason));
            }
        }

        scope_exit discard{[&] noexcept { ::DeleteFileW(staged.c_str()); }};
        auto stream = unique_resource{handle, CloseFile{}};
        const auto fail = [&](const std::string_view reason) {
            stream.reset();
            ::DeleteFileW(staged.c_str());
            panic("cannot write {}: {}", narrow(file.native()), reason);
        };

        for (auto remaining = bytes; not remaining.empty();) {
            const auto size = static_cast<DWORD>(std::min(remaining.size(), std::size_t{chunk_size}));
            DWORD written{};
            if (not ::WriteFile(stream.get(), remaining.data(), size, &written, nullptr)) {
                fail(system_message(::GetLastError()));
            }

            if (written == 0u) {
                fail("no progress");
            }

            remaining.remove_prefix(written);
        }

        if (const auto reason = publish(stream.get(), absolute); reason != ERROR_SUCCESS) {
            if (not one_of(
                reason,
                DWORD{ERROR_INVALID_PARAMETER},
                DWORD{ERROR_NOT_SUPPORTED},
                DWORD{ERROR_INVALID_FUNCTION}
            )) {
                fail(system_message(reason));
            }

            stream.reset();
            if (not ::MoveFileExW(staged.c_str(), absolute.c_str(), MOVEFILE_REPLACE_EXISTING)) {
                fail(system_message(::GetLastError()));
            }
        }
        discard.release();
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
        const auto path = root() / relative;
        const auto handle = ::CreateFileW(
            path.c_str(),
            GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr
        );
        if (handle == INVALID_HANDLE_VALUE) {
            const auto error = ::GetLastError();
            if (not one_of(error, DWORD{ERROR_FILE_NOT_FOUND}, DWORD{ERROR_PATH_NOT_FOUND})) {
                panic("cannot read {}: {}", narrow(path.native()), system_message(error));
            }

            return built_in(relative).transform([](const std::string_view text) {
                return std::string{text};
            });
        }

        const auto file = unique_resource{handle, CloseFile{}};
        std::array<char, chunk_size> buffer;
        std::string contents{};
        DWORD read{};
        do {
            if (not ::ReadFile(file.get(), buffer.data(), chunk_size, &read, nullptr)) {
                panic("cannot read {}: {}", narrow(path.native()), system_message(::GetLastError()));
            }

            contents.append(buffer.data(), read);
        } while (read != 0u);

        return contents;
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
