#pragma once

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
    };

    [[nodiscard]] consteval BitField bit_field(const std::meta::info member) {
        const auto offset = std::meta::offset_of(member);

        return {
            .shift = static_cast<std::size_t>(offset.bytes * CHAR_BIT + offset.bits),
            .width = std::meta::bit_size_of(member),
        };
    }

    template<std::unsigned_integral T>
    [[nodiscard]] constexpr T bits_at(const T word, const BitField field) {
        return static_cast<T>(word >> field.shift & ((T{1} << field.width) - T{1}));
    }

    template<std::unsigned_integral T>
    [[nodiscard]] constexpr T with_bits(const T word, const BitField field, const T value) {
        const auto mask = static_cast<T>(((T{1} << field.width) - T{1}) << field.shift);

        return static_cast<T>((word & ~mask) | (value << field.shift & mask));
    }

    template<std::unsigned_integral T>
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
