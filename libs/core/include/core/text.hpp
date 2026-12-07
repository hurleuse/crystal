#pragma once

#include "core/cstring_view.hpp"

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

            for (auto&& part : parts) {
                result.append(separator).append(std::string_view{part});
            }

            return result.erase(0uz, separator.size());
        }};
    }

    [[nodiscard]] constexpr std::string titled(
        const std::string_view identifier,
        const std::span<const std::string_view> acronyms = {}
    ) {
        return identifier
            | std::views::split('_')
            | std::views::filter(std::not_fn(std::ranges::empty))
            | std::views::enumerate
            | std::views::transform([acronyms](const auto& entry) {
                const auto& [index, word] = entry;
                std::string text{std::from_range, word};
                const auto minor = index != 0
                    and one_of(text, "a", "an", "and", "at", "for", "in", "of", "on", "the", "to");
                const auto raised = std::ranges::contains(acronyms, text) ? text.size() : minor ? 0uz : 1uz;
                std::ranges::transform(text | std::views::take(raised), text.begin(), ascii_upper);

                return text;
            })
            | joined(" ");
    }

    [[nodiscard]] constexpr std::string elided(const std::string_view line, const std::size_t limit) {
        return line.size() <= limit ? std::string{line} : std::string{line.substr(0uz, limit)} + "...";
    }

    constexpr CStringView copy_terminated(const std::span<char> buffer, const std::string_view text) {
        if (buffer.empty()) {
            return {};
        }

        const auto count = std::min(text.size(), buffer.size() - 1uz);
        std::char_traits<char>::move(buffer.data(), text.data(), count);
        buffer[count] = '\0';

        return *CStringView::from_terminated(buffer.first(count + 1uz));
    }

    [[nodiscard]] constexpr std::string_view trimmed(const std::string_view text) {
        constexpr std::string_view whitespace{" \t\r\n"};
        const auto leading = text.substr(std::min(text.find_first_not_of(whitespace), text.size()));

        return leading.substr(0uz, leading.find_last_not_of(whitespace) + 1uz);
    }

    // Splitting with std::views::split runs a compile-time caller over many texts past GCC's constexpr operation limit.
    [[nodiscard]] constexpr bool mentions(const std::string_view text, const std::string_view keywords) {
        const auto end = keywords.find(' ');

        return text.contains(keywords.substr(0uz, end))
            or (end != std::string_view::npos and mentions(text, keywords.substr(end + 1uz)));
    }

    [[nodiscard]] constexpr std::string_view leading_words(const std::string_view identifier, const std::size_t count) {
        const auto end = identifier.find('_');

        if (count == 1uz or end == std::string_view::npos) {
            return identifier.substr(0uz, end);
        }

        return identifier.substr(0uz, end + 1uz + leading_words(identifier.substr(end + 1uz), count - 1uz).size());
    }

    template<std::integral T>
    [[nodiscard]] constexpr std::string decimal(const T value) {
        std::array<char, std::numeric_limits<T>::digits10 + 2> digits{};
        const auto [end, _] = std::to_chars(digits.data(), digits.data() + digits.size(), value);

        return {digits.data(), end};
    }

    template<typename T>
    [[nodiscard]] constexpr std::optional<T> from_decimal(const std::string_view text) {
        T value{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);

        return error == std::errc{} and end == text.data() + text.size() ? std::optional{value} : std::nullopt;
    }

    template<typename T>
    [[nodiscard]] constexpr bool begins_decimal(const std::string_view text) {
        return from_decimal<T>(std::string{text} + '0').has_value();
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
