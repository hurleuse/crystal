#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <climits>
#include <concepts>
#include <cstddef>
#include <limits>
#include <meta>
#include <optional>
#include <ranges>
#include <span>
#include <type_traits>
#include <utility>

#include "core/error.hpp"
#include "core/ranges.hpp"
#include "core/reflect.hpp"

namespace crystal {
    template<typename R>
    concept ByteRange = std::ranges::sized_range<R> and std::same_as<std::ranges::range_value_t<R>, std::byte>;

    template<typename... Ts>
        requires (std::is_trivially_copyable_v<Ts> and ...)
    [[nodiscard]] constexpr std::array<std::byte, (0uz + ... + sizeof(Ts))> bytes_of(const Ts&... values) {
        std::array<std::byte, (0uz + ... + sizeof(Ts))> result{};
        auto out = result.begin();
        ((out = std::ranges::copy(std::bit_cast<std::array<std::byte, sizeof(Ts)>>(values), out).out), ...);

        return result;
    }

    template<reflect::Enumeration auto First, decltype(First)... Rest>
    inline constexpr auto mask_of = (std::to_underlying(Rest) | ... | std::to_underlying(First));

    template<reflect::Enumeration E>
    [[nodiscard]] constexpr E with_flag(const E flags, const E flag, const bool enabled = true) {
        const auto bits = std::to_underlying(flags);
        const auto mask = std::to_underlying(flag);

        return static_cast<E>(enabled ? bits | mask : bits & ~mask);
    }

    template<reflect::Enumeration auto First, decltype(First)... Rest>
    [[nodiscard]] constexpr decltype(First) with_flags(const decltype(First) flags) {
        return static_cast<decltype(First)>(std::to_underlying(flags) | mask_of<First, Rest...>);
    }

    template<reflect::Enumeration auto First, decltype(First)... Rest>
    [[nodiscard]] constexpr bool any_set(const decltype(First) flags) {
        return (std::to_underlying(flags) & mask_of<First, Rest...>) != 0;
    }

    struct BitField {
        std::size_t shift;
        std::size_t width;

        [[nodiscard]] constexpr bool fits(const std::size_t digits) const noexcept {
            return shift <= digits and width <= digits - shift;
        }
    };

    template<typename T>
    concept UnsignedWord = std::unsigned_integral<T> and std::same_as<T, std::remove_cv_t<T>>
        and not std::same_as<T, bool>;

    template<UnsignedWord T, std::endian Order = std::endian::little>
    [[nodiscard]] constexpr std::optional<T> read_word(std::span<const std::byte>& source) noexcept {
        const auto prefix = take_prefix(source, sizeof(T));
        if (not prefix) {
            return std::nullopt;
        }

        std::array<std::byte, sizeof(T)> bytes{};
        std::ranges::copy(*prefix, bytes.begin());
        const auto value = std::bit_cast<T>(bytes);

        return Order == std::endian::native ? value : std::byteswap(value);
    }

    template<std::endian Order = std::endian::little, UnsignedWord T>
    [[nodiscard]] constexpr bool write_word(std::span<std::byte>& destination, const T value) noexcept {
        const auto prefix = take_prefix(destination, sizeof(T));
        if (not prefix) {
            return false;
        }

        const auto stored = Order == std::endian::native ? value : std::byteswap(value);
        std::ranges::copy(std::bit_cast<std::array<std::byte, sizeof(T)>>(stored), prefix->begin());

        return true;
    }

    [[nodiscard]] consteval BitField bit_field(const std::meta::info member) {
        const auto offset = std::meta::offset_of(member);

        return {
            .shift = static_cast<std::size_t>(offset.bytes * CHAR_BIT + offset.bits),
            .width = std::meta::bit_size_of(member),
        };
    }

    template<UnsignedWord T>
    [[nodiscard]] constexpr T low_bits(const std::size_t width) {
        constexpr auto digits = static_cast<std::size_t>(std::numeric_limits<T>::digits);
        if (width > digits) {
            panic("cannot fit {} bits in a {}-bit word", width, digits);
        }

        return width == 0uz ? T{} : static_cast<T>(std::numeric_limits<T>::max() >> (digits - width));
    }

    template<UnsignedWord T>
    [[nodiscard]] constexpr T bits_at(const T word, const BitField field) {
        if (not field.fits(std::numeric_limits<T>::digits)) {
            panic("invalid bit field at {} of width {}", field.shift, field.width);
        }

        return field.width == 0uz ? T{} : static_cast<T>((word >> field.shift) & low_bits<T>(field.width));
    }

    template<UnsignedWord T>
    [[nodiscard]] constexpr T with_bits(const T word, const BitField field, const T value) {
        if (not field.fits(std::numeric_limits<T>::digits)) {
            panic("invalid bit field at {} of width {}", field.shift, field.width);
        }

        if (field.width == 0uz) {
            return word;
        }

        const auto low_mask = low_bits<T>(field.width);
        const auto mask = static_cast<T>(low_mask << field.shift);
        const auto inserted = static_cast<T>((value & low_mask) << field.shift);

        return static_cast<T>((word & ~mask) | inserted);
    }

    template<UnsignedWord T>
    [[nodiscard]] constexpr bool has_bit(const T bits, const std::size_t place) {
        return bits_at(
            bits,
            {
                .shift = place,
                .width = 1uz,
            }
        ) != T{};
    }
}
