#pragma once

#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <functional>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>

namespace crystal::memory {
    struct Address {
        std::uintptr_t address;

        constexpr Address(const std::uintptr_t value) : address{value} {}

        template<typename T>
        Address(T* const pointer) : address{reinterpret_cast<std::uintptr_t>(pointer)} {}

        template<typename T>
            requires std::is_pointer_v<T>
        [[nodiscard]] T as() const {
            return reinterpret_cast<T>(address);
        }

        [[nodiscard]] constexpr Address operator+(const std::integral auto offset) const {
            return Address{address + static_cast<std::uintptr_t>(offset)};
        }

        [[nodiscard]] constexpr std::ptrdiff_t operator-(const Address other) const {
            return static_cast<std::ptrdiff_t>(address - other.address);
        }

        [[nodiscard]] constexpr std::strong_ordering operator<=>(const Address&) const = default;
    };

    // A function or an object of the program at a known address.
    template<typename T>
    struct Symbol {
        using Target = T;

        Address address;

        [[nodiscard]] T* get() const {
            return address.as<T*>();
        }

        template<typename... Args>
            requires std::invocable<T*, Args...>
        decltype(auto) operator()(Args&&... args) const noexcept(std::is_nothrow_invocable_v<T*, Args...>) {
            return std::invoke(get(), std::forward<Args>(args)...);
        }
    };

    template<typename T>
        requires std::is_trivially_copyable_v<T>
    [[nodiscard]] T read(const Address place) {
        T value{};
        std::memcpy(&value, place.as<const void*>(), sizeof(T));

        return value;
    }

    [[nodiscard]] inline std::optional<Address> follow(Address current, const std::span<const std::size_t> offsets) {
        for (const auto offset : offsets) {
            current = Address{read<std::uintptr_t>(current + offset)};

            if (current.address == 0u) {
                return std::nullopt;
            }
        }

        return current;
    }
}

template<>
struct std::formatter<crystal::memory::Address> : std::formatter<const void*> {
    std::format_context::iterator format(const crystal::memory::Address address, std::format_context& context) const {
        return std::formatter<const void*>::format(address.as<const void*>(), context);
    }
};
