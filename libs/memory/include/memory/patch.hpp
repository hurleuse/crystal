#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <ranges>
#include <safetyhook.hpp>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>
#include <windows.h>

#include "core/bytes.hpp"
#include "core/error.hpp"
#include "memory/address.hpp"

namespace crystal::memory {
    template<ByteRange R>
    void write(const Address place, R&& bytes) {
        const std::span region{place.as<std::byte*>(), std::ranges::size(bytes)};
        DWORD previous{};
        checked<LastError>(::VirtualProtect, region.data(), region.size(), DWORD{PAGE_EXECUTE_READWRITE}, &previous);
        std::ranges::copy(std::forward<R>(bytes), region.begin());
        checked<LastError>(::VirtualProtect, region.data(), region.size(), previous, &previous);
        checked<LastError>(::FlushInstructionCache, ::GetCurrentProcess(), region.data(), region.size());
    }

    // Bytes that are put back when the patch goes away.
    class Patch {
    public:
        template<ByteRange R>
        Patch(const Address place, R&& replacement)
            : place_{place}, original_{place.as<std::byte*>(), place.as<std::byte*>() + std::ranges::size(replacement)} {
            write(place_, std::forward<R>(replacement));
        }

        Patch(const Patch&) = delete;
        Patch& operator=(const Patch&) = delete;

        ~Patch() {
            write(place_, original_);
        }

    private:
        Address place_;
        std::vector<std::byte> original_;
    };

    // Memory within reach of a relative branch from target, kept until the process ends.
    template<typename T>
    [[nodiscard]] std::span<T> allocate_near(const Address target, const std::size_t count) {
        static std::deque<safetyhook::Allocation> kept{};

        const auto& block = kept.emplace_back(checked(
            safetyhook::Allocator::global()->allocate_near({target.as<std::uint8_t*>()}, count * sizeof(T))
        ));

        return {reinterpret_cast<T*>(block.data()), count};
    }

    inline constexpr auto relative_branch_length = 1uz + sizeof(std::int32_t);

    struct CodeSpan {
        Address begin;
        Address end;
    };

    // Makes the code of a span jump from its beginning to its end.
    inline void skip(const CodeSpan span) {
        constexpr std::uint8_t jump{0xE9};
        const auto& [begin, end] = span;

        write(begin, bytes_of(jump, static_cast<std::int32_t>(end - (begin + relative_branch_length))));
    }

    // Makes a function jump to a replacement, for one whose own code is never wanted again.
    template<typename F>
    void reroute(const Symbol<F> target, std::type_identity_t<F>* const replacement) {
        constexpr std::array<std::uint8_t, 2> load_rax{0x48, 0xB8};
        constexpr std::array<std::uint8_t, 2> jump_rax{0xFF, 0xE0};

        write(target.get(), bytes_of(load_rax, reinterpret_cast<std::uintptr_t>(replacement), jump_rax));
    }
}
