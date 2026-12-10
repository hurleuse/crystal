#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <span>
#include <string>
#include <string_view>
#include <windows.h>
#include <winternl.h>

#include "core/bytes.hpp"
#include "core/module.hpp"
#include "core/scope.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        [[nodiscard]] bool runs_host(const DWORD process) {
            const auto handle = make_unique_resource_checked(
                ::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, process),
                nullptr,
                ::CloseHandle
            );
            if (handle.get() == nullptr) {
                return false;
            }

            auto image = std::wstring(UNICODE_STRING_MAX_CHARS, L'\0');
            auto size = static_cast<DWORD>(image.size());

            return ::WaitForSingleObject(handle.get(), 0) == WAIT_TIMEOUT
                and ::QueryFullProcessImageNameW(handle.get(), 0, image.data(), &size)
                and std::filesystem::path{std::wstring_view{image.data(), size}}.filename()
                    == Module::self().path().filename();
        }

        // The game keeps its process id in this marker while it runs and offers safe mode when it starts and finds
        // one. Removing a marker left by a run that is gone answers that question with No.
        void remove_stale_marker() {
            std::filesystem::path marker{L"__"};
            marker += Module::self().path().stem();
            std::array<char, sizeof(DWORD)> bytes{};
            if (not std::ifstream{marker, std::ios::binary}.read(bytes.data(), sizeof(DWORD))) {
                return;
            }

            std::span<const std::byte> unread = std::as_bytes(std::span{bytes});
            if (not runs_host(*read_word<DWORD>(unread))) {
                std::filesystem::remove(marker);
            }
        }

        struct SafeMode : Component<SafeMode> {
            static void post_start() {
                remove_stale_marker();
            }
        };
    }
}
