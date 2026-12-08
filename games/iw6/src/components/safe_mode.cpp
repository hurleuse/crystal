#include <fstream>

namespace crystal {
    namespace {
        [[nodiscard]] bool runs_host(const DWORD process) {
            const std::unique_ptr<void, decltype(&::CloseHandle)> handle{
                ::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, process),
                ::CloseHandle,
            };

            auto image = std::wstring(UNICODE_STRING_MAX_CHARS, L'\0');
            auto size = static_cast<DWORD>(image.size());

            return handle != nullptr
                and ::WaitForSingleObject(handle.get(), 0) == WAIT_TIMEOUT
                and ::QueryFullProcessImageNameW(handle.get(), 0, image.data(), &size)
                and std::filesystem::path{std::wstring_view{image.data(), size}}.filename()
                    == Module::self().path().filename();
        }

        // The game keeps its process id in this marker while it runs and offers safe mode when it starts and finds
        // one. Removing a marker left by a run that is gone answers that question with No.
        void remove_stale_marker() {
            std::filesystem::path marker{L"__"};
            marker += Module::self().path().stem();
            DWORD owner{};
            const bool read{
                std::ifstream{marker, std::ios::binary}.read(reinterpret_cast<char*>(&owner), sizeof(owner))
            };

            if (read and not runs_host(owner)) {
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
