#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <corecrt_startup.h>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iterator>
#include <ranges>
#include <span>
#include <string_view>
#include <vector>
#include <windows.h>
#include <winternl.h>

#include "core/error.hpp"
#include "core/log.hpp"
#include "core/module.hpp"
#include "core/ranges.hpp"
#include "core/text.hpp"
#include "loader/loader.hpp"

namespace crystal::loader {
    namespace {
        // The game reads its thread-local data at fixed offsets from the start of the block its _tls_index selects.
        // It is given this executable's block, so these bytes have to lead it, right after the CRT's _tls_start
        // pointer. The linker lays .tls$ out in link order: CMakeLists.txt puts this object first for whatever links
        // crystal::loader, and adopt_tls checks the result.
        thread_local constinit std::array<std::byte, 0x1000> tls_slot{};
        constexpr auto tls_slot_offset = sizeof(void*);

        constinit std::atomic<HMODULE> hosted{};
        constinit _onexit_table_t game_exit_handlers{};

        // A program without thread-local data has no TLS directory.
        [[nodiscard]] const IMAGE_TLS_DIRECTORY* tls_of(const Module image) {
            const auto& [address, size] = image.headers().OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS];

            return size != 0u ? image.at<const IMAGE_TLS_DIRECTORY>(address) : nullptr;
        }

        void adopt_tls(const IMAGE_TLS_DIRECTORY& tls) {
            const auto& [initial_begin, initial_end, game_index, _, zero_fill, _] = tls;
            // This executable has the slot above, so it has a directory.
            const auto& own = *checked<NonNull>(tls_of(Module::self()));

            const std::span initial{
                reinterpret_cast<const std::byte*>(initial_begin),
                reinterpret_cast<const std::byte*>(initial_end),
            };

            const auto index = *reinterpret_cast<const DWORD*>(own.AddressOfIndex);
            // TEB::ThreadLocalStoragePointer, which winternl.h only shows as Reserved1[11].
            auto* const block = static_cast<std::byte**>(NtCurrentTeb()->Reserved1[11])[index];

            const auto needed = initial.size() + zero_fill;

            if (tls_slot.data() != block + tls_slot_offset or needed > tls_slot_offset + tls_slot.size()) {
                panic("the game's {} bytes of TLS do not fit a slot at offset {}", needed, tls_slot.data() - block);
            }

            for (auto* const front : {reinterpret_cast<std::byte*>(own.StartAddressOfRawData), block}) {
                std::ranges::copy(initial, front);
            }

            *reinterpret_cast<DWORD*>(game_index) = index;
        }

        void notify(const Module game, const DWORD reason) {
            if (const auto* const tls = tls_of(game)) {
                const auto* const callbacks = reinterpret_cast<const PIMAGE_TLS_CALLBACK*>(tls->AddressOfCallBacks);

                for (const auto callback : until_zero(callbacks)) {
                    callback(game.handle, reason, nullptr);
                }
            }
        }

        // .CRT$XLA to .CRT$XLZ make up this executable's TLS callback array (mingw-w64 tlssup.c), which the loader
        // runs on every thread start and exit.
        [[gnu::used, gnu::section(".CRT$XLB")]] constinit const PIMAGE_TLS_CALLBACK relay =
            [](void*, const DWORD reason, void*) {
                if (auto* const game = hosted.load()) {
                    notify(Module{.handle = game}, reason);
                }
            };

        // The game shares ucrtbase with this executable, so its atexit handlers would join the mod's static
        // destructors in one list and its exit would run those while other threads are still inside hooks. Its
        // handlers get a list of their own, and exit ends the process after running it: the mod's destructors
        // never run.
        int keep_exit_handler(const _PVFV handler) {
            return ::_register_onexit_function(&game_exit_handlers, reinterpret_cast<_onexit_t>(handler));
        }

        [[noreturn]] void exit_game(const int code) {
            ::_execute_onexit_table(&game_exit_handlers);
            ::ExitProcess(static_cast<UINT>(code));
        }

        // Binds what the game imports, each name to its replacement where it has one, and gives the names replaced.
        [[nodiscard]] std::vector<std::string_view> bind_imports(const Module game, const Imports& imports) {
            std::vector<std::string_view> replaced{};

            const auto libraries = until_zero(
                game.directory<const IMAGE_IMPORT_DESCRIPTOR>(IMAGE_DIRECTORY_ENTRY_IMPORT),
                &IMAGE_IMPORT_DESCRIPTOR::Name
            );

            for (const auto& library : libraries) {
                const auto provider = Module::load(game.at<const char>(library.Name));
                const auto lookups = until_zero(game.at<const std::uintptr_t>(library.OriginalFirstThunk));
                std::vector<std::uintptr_t> bound{};

                const auto exported = [&](const char* const name) {
                    return std::bit_cast<std::uintptr_t>(provider.symbol<void()>(name));
                };

                for (const auto entry : lookups) {
                    if (IMAGE_SNAP_BY_ORDINAL(entry)) {
                        bound.push_back(exported(MAKEINTRESOURCEA(IMAGE_ORDINAL(entry))));
                    } else {
                        const auto* const name = game.at<const IMAGE_IMPORT_BY_NAME>(static_cast<DWORD>(entry))->Name;
                        const auto replacement = imports.replacement(name);

                        if (replacement) {
                            replaced.emplace_back(name);
                        }

                        // A replaced import is not looked up: the library may not export it at all.
                        bound.push_back(replacement ? *replacement : exported(name));
                    }
                }

                // Most linkers put the import address table in read-only data and leave it to the Windows loader
                // to unprotect it while it binds.
                const std::span thunks{game.at<std::uintptr_t>(library.FirstThunk), bound.size()};
                DWORD previous{};

                checked<LastError>(::VirtualProtect, thunks.data(), thunks.size_bytes(), DWORD{PAGE_READWRITE}, &previous);
                std::ranges::copy(bound, thunks.begin());
                checked<LastError>(::VirtualProtect, thunks.data(), thunks.size_bytes(), previous, &previous);
            }

            std::ranges::sort(replaced);
            const auto extra = std::ranges::unique(replaced);
            replaced.erase(extra.begin(), extra.end());

            return replaced;
        }
    }

    // The Windows loader maps an executable that is loaded as a library and registers its unwind tables, but binds
    // no imports, allocates no thread-local storage and runs no TLS callbacks for it.
    void run(
        const std::filesystem::path& executable,
        const std::uintptr_t expected_base,
        Imports imports,
        void (*const loaded)()
    ) {
        const auto requested = std::ranges::distance(imports.names());

        // These two stand in for functions of the C runtime, which not every game imports.
        ::_initialize_onexit_table(&game_exit_handlers);
        imports.replace("_crt_atexit", keep_exit_handler);
        imports.replace("exit", exit_game);

        const auto game = Module::load(executable);

        if (const auto base = reinterpret_cast<std::uintptr_t>(game.handle); base != expected_base) {
            panic("{} loaded at {:#x} instead of {:#x}", narrow(executable.native()), base, expected_base);
        }

        if (const auto* const tls = tls_of(game)) {
            adopt_tls(*tls);
        }

        const auto replaced = bind_imports(game, imports);

        // A replacement the mod asked for and the game never calls would be dead code that reads like a fix.
        const auto unbound = imports.names() | std::views::take(requested)
            | std::views::filter([&replaced](const std::string_view name) {
                return not std::ranges::binary_search(replaced, name);
            })
            | std::ranges::to<std::vector>();

        if (not unbound.empty()) {
            panic("{} does not import {}", narrow(executable.native()), unbound);
        }

        log::debug("replaced the imports {}", replaced);

        // GetModuleHandle(nullptr) returns PEB::ImageBaseAddress, which winternl.h only shows as Reserved3[1]. The
        // game creates its window and loads its resources through that handle.
        NtCurrentTeb()->ProcessEnvironmentBlock->Reserved3[1] = game.handle;

        hosted = game.handle;
        notify(game, DLL_PROCESS_ATTACH);
        log::info("hosting {}", narrow(executable.native()));

        const auto entry = std::bit_cast<int (*)()>(
            game.at<std::byte>(game.headers().OptionalHeader.AddressOfEntryPoint)
        );

        loaded();
        ::ExitProcess(static_cast<UINT>(entry()));
    }
}
