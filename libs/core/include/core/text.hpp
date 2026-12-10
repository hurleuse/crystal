#pragma once

#include <algorithm>
#include <array>
#include <charconv>
#include <concepts>
#include <cstddef>
#include <filesystem>
#include <format>
#include <functional>
#include <iterator>
#include <limits>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>

#include "core/cstring_view.hpp"
#include "core/ranges.hpp"

namespace crystal {
    [[nodiscard]] inline std::string narrow(const std::wstring_view text) {
        return std::filesystem::path{text}.string();
    }

    template<char From, char To>
    inline constexpr auto ascii_shift = []<typename C>(const C character) -> C {
        return between(character, C{From}, C{From + 25}) ? static_cast<C>(character - C{From} + C{To}) : character;
    };

    inline constexpr auto ascii_lower = ascii_shift<'A', 'a'>;
    inline constexpr auto ascii_upper = ascii_shift<'a', 'A'>;

    [[nodiscard]] constexpr auto joined(const std::string_view separator) {
        return RangeClosure{[separator]<std::ranges::input_range Parts>(Parts&& parts) {
            std::string result{};
            bool first{true};

            for (auto&& part : parts) {
                if (not std::exchange(first, false)) {
                    result.append(separator);
                }

                result.append(std::string_view{part});
            }

            return result;
        }};
    }

    [[nodiscard]] constexpr std::string titled(
        const std::string_view identifier,
        const std::span<const std::string_view> acronyms = {}
    ) {
        std::string result{};
        result.reserve(identifier.size());

        for (const auto part : identifier | std::views::split('_') | std::views::filter(std::not_fn(std::ranges::empty))) {
            const std::string_view word{part};
            const auto first = result.empty();
            const auto minor = not first
                and one_of(word, "a", "an", "and", "at", "for", "in", "of", "on", "the", "to");
            const auto raised = std::ranges::contains(acronyms, word) ? word.size() : minor ? 0uz : 1uz;

            if (not first) {
                result.push_back(' ');
            }

            std::ranges::transform(word.substr(0uz, raised), std::back_inserter(result), ascii_upper);
            result.append(word.substr(raised));
        }

        return result;
    }

    [[nodiscard]] constexpr std::string elided(const std::string_view line, const std::size_t limit) {
        if (line.size() <= limit) {
            return std::string{line};
        }

        std::string result{};
        result.reserve(limit + 3uz);
        result.append(line.substr(0uz, limit)).append("...");

        return result;
    }

    template<typename... Args>
    [[nodiscard]] std::string_view format_into(
        const std::span<char> buffer,
        const std::format_string<Args...> pattern,
        Args&&... args
    ) {
        if (buffer.empty()) {
            return {};
        }

        const auto end = std::format_to_n(buffer.data(), std::ssize(buffer), pattern, std::forward<Args>(args)...).out;

        return {buffer.data(), end};
    }

    constexpr CStringView copy_terminated(const std::span<char> buffer, const std::string_view text) {
        if (buffer.empty()) {
            return {};
        }

        const auto count = std::min(text.size(), buffer.size() - 1uz);
        if (count != 0uz) {
            std::char_traits<char>::move(buffer.data(), text.data(), count);
        }

        buffer[count] = '\0';

        return *CStringView::from_terminated(buffer.first(count + 1uz));
    }

    [[nodiscard]] constexpr std::string_view trimmed(const std::string_view text) {
        constexpr std::string_view whitespace{" \t\r\n"};
        const auto leading = text.substr(std::min(text.find_first_not_of(whitespace), text.size()));

        return leading.substr(0uz, leading.find_last_not_of(whitespace) + 1uz);
    }

    [[nodiscard]] constexpr std::optional<std::pair<std::string_view, std::string_view>> split_once(
        const std::string_view text,
        const char delimiter
    ) noexcept {
        const auto pos = text.find(delimiter);
        if (pos == std::string_view::npos) {
            return std::nullopt;
        }

        return std::pair{text.substr(0uz, pos), text.substr(pos + 1uz)};
    }

    // Splitting with std::views::split runs a compile-time caller over many texts past GCC's constexpr operation limit.
    [[nodiscard]] constexpr bool mentions(const std::string_view text, std::string_view keywords) {
        while (not keywords.empty()) {
            const auto end = keywords.find(' ');
            if (end != 0uz and text.contains(keywords.substr(0uz, end))) {
                return true;
            }

            if (end == std::string_view::npos) {
                break;
            }

            keywords.remove_prefix(end + 1uz);
        }

        return false;
    }

    [[nodiscard]] constexpr std::string_view leading_words(const std::string_view identifier, const std::size_t count) {
        if (count == 0uz) {
            return identifier.substr(0uz, 0uz);
        }

        auto end = identifier.find('_');
        for (auto words = 1uz; words < count and end != std::string_view::npos; ++words) {
            end = identifier.find('_', end + 1uz);
        }

        return identifier.substr(0uz, end);
    }

    template<std::integral T>
    [[nodiscard]] constexpr std::string decimal(const T value) {
        std::array<char, std::numeric_limits<T>::digits10 + 2> digits{};
        const auto [end, _] = std::to_chars(digits.data(), digits.data() + digits.size(), value);

        return {digits.data(), end};
    }

    template<typename T>
    [[nodiscard]] constexpr std::optional<T> from_decimal(const std::string_view text) {
        if (text.empty()) {
            return std::nullopt;
        }

        T value{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);

        return error == std::errc{} and end == text.data() + text.size() ? std::optional{value} : std::nullopt;
    }

    template<typename T>
    [[nodiscard]] constexpr bool begins_decimal(const std::string_view text) {
        if (text.empty() or (text == "-" and std::is_signed_v<T>)) {
            return true;
        }

        T value{};
        const auto last = text.data() + text.size();
        const auto [end, error] = std::from_chars(text.data(), last, value);
        if constexpr (std::floating_point<T>) {
            if (one_of(text, ".", "-.")) {
                return true;
            }

            if (end != text.data() and end != last) {
                return one_of(std::string_view{end, last}, "e", "e+", "e-", "E", "E+", "E-");
            }
        }

        return error == std::errc{} and end == last;
    }

    template<const auto& Compare>
    inline constexpr auto case_insensitive = [](const std::string_view text, const std::string_view other) {
        return Compare(text, other, {}, ascii_lower, ascii_lower);
    };

    inline constexpr auto iequals = case_insensitive<std::ranges::equal>;
    inline constexpr auto istarts_with = case_insensitive<std::ranges::starts_with>;
    inline constexpr auto icontains = case_insensitive<std::ranges::contains_subrange>;

    [[nodiscard]] std::string vformat(std::string_view pattern, std::format_args args);

    template<typename... Args>
    [[nodiscard]] std::string formatted(const std::format_string<Args...> pattern, Args&&... args) {
        return crystal::vformat(pattern.get(), std::make_format_args(args...));
    }
}
