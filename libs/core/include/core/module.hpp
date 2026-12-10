#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <windows.h>
#include <winternl.h>

#include "core/error.hpp"

// An array of unknown bound, because GCC rejects reading the rest of the image through an object the size of the
// DOS header.
extern "C" std::byte __ImageBase[];

namespace crystal {
    struct Module {
        HMODULE handle;

        [[nodiscard]] static Module self() {
            return Module{.handle = reinterpret_cast<HMODULE>(__ImageBase)};
        }

        [[nodiscard]] static Module load(const std::filesystem::path& file) {
            return Module{.handle = checked<LastError>(::LoadLibraryW, file.c_str())};
        }

        [[nodiscard]] std::filesystem::path path() const {
            auto buffer = std::wstring(UNICODE_STRING_MAX_CHARS, L'\0');
            buffer.resize(checked<LastError>(::GetModuleFileNameW, handle, buffer.data(), UNICODE_STRING_MAX_CHARS));

            return buffer;
        }

        template<typename T>
        [[nodiscard]] T* at(const DWORD rva) const {
            return reinterpret_cast<T*>(reinterpret_cast<std::byte*>(handle) + rva);
        }

        [[nodiscard]] const IMAGE_NT_HEADERS& headers() const {
            return *at<const IMAGE_NT_HEADERS>(static_cast<DWORD>(at<const IMAGE_DOS_HEADER>(0)->e_lfanew));
        }

        template<typename T>
        [[nodiscard]] T* directory(const std::size_t entry) const {
            return at<T>(headers().OptionalHeader.DataDirectory[entry].VirtualAddress);
        }

        [[nodiscard]] std::span<const std::byte> section(const std::string_view name) const {
            const auto& nt = headers();
            const auto first_section = reinterpret_cast<std::uintptr_t>(&nt.OptionalHeader)
                + nt.FileHeader.SizeOfOptionalHeader;
            const std::span sections{
                reinterpret_cast<const IMAGE_SECTION_HEADER*>(first_section),
                nt.FileHeader.NumberOfSections,
            };
            const auto found = std::ranges::find(sections, name, [](const IMAGE_SECTION_HEADER& header) {
                const std::string_view padded{reinterpret_cast<const char*>(header.Name), sizeof(header.Name)};

                return padded.substr(0, padded.find('\0'));
            });

            if (found == sections.end()) {
                return {};
            }

            return {at<const std::byte>(found->VirtualAddress), found->Misc.VirtualSize};
        }

        // A section the linker filled with objects of one type (gnu::section), which is how suites and components
        // register themselves. A module that has none of them has no such section.
        template<typename T>
        [[nodiscard]] std::span<const T> entries(const std::string_view section_name) const {
            const auto bytes = section(section_name);

            return {reinterpret_cast<const T*>(bytes.data()), bytes.size() / sizeof(T)};
        }

        template<typename F>
            requires std::is_function_v<F>
        [[nodiscard]] F* symbol(const char* const name) const {
            return std::bit_cast<F*>(checked<LastError>(::GetProcAddress, handle, name));
        }
    };
}
