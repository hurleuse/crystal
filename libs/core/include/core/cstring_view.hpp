#pragma once

#include <concepts>
#include <cstddef>
#include <meta>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace crystal {
    // P3655R6. The backing characters and their final terminator must outlive the view.
    template<typename Char, typename Traits = std::char_traits<Char>>
    class BasicCStringView {
        using View = std::basic_string_view<Char, Traits>;

    public:
        constexpr BasicCStringView() noexcept = default;
        constexpr BasicCStringView(const Char* text) noexcept : text_{text} {}
        // The caller provides an accessible NUL at text[count].
        constexpr BasicCStringView(const Char* text, const std::size_t count) noexcept : text_{text, count} {}
        BasicCStringView(std::nullptr_t) = delete;

        template<typename Allocator>
        constexpr BasicCStringView(const std::basic_string<Char, Traits, Allocator>& text) noexcept
            : text_{text} {}

        template<typename Allocator>
        BasicCStringView(const std::basic_string<Char, Traits, Allocator>&&) = delete;

        // The span includes the terminator. Earlier NULs are part of the text.
        template<std::ranges::borrowed_range Buffer>
            requires std::convertible_to<Buffer&&, std::span<const Char>>
        [[nodiscard]] static constexpr std::optional<BasicCStringView> from_terminated(Buffer&& source)
            noexcept(noexcept(std::span<const Char>{std::forward<Buffer>(source)})) {
            const std::span<const Char> buffer{std::forward<Buffer>(source)};

            if (buffer.empty() or buffer.back() != Char{}) {
                return std::nullopt;
            }

            return BasicCStringView{View{buffer.data(), buffer.size() - 1uz}};
        }

        [[nodiscard]] static consteval BasicCStringView static_copy(const View text) {
            return BasicCStringView{View{std::define_static_string(text), text.size()}};
        }

        friend constexpr auto operator<=>(BasicCStringView, BasicCStringView) = default;

        [[nodiscard]] constexpr operator View() const noexcept { return text_; }
        [[nodiscard]] constexpr const Char* data() const noexcept { return text_.data(); }
        [[nodiscard]] constexpr auto size() const noexcept { return text_.size(); }
        [[nodiscard]] constexpr bool empty() const noexcept { return text_.empty(); }
        [[nodiscard]] constexpr auto begin() const noexcept { return text_.begin(); }
        [[nodiscard]] constexpr auto end() const noexcept { return text_.end(); }
        [[nodiscard]] constexpr const Char& operator[](const std::size_t pos) const noexcept {
            return terminated()[pos];
        }

        [[nodiscard]] constexpr const Char& at(const std::size_t pos) const {
            return terminated().at(pos);
        }

        [[nodiscard]] constexpr std::span<const Char> terminated() const noexcept {
            return {data(), size() + 1uz};
        }

        // Requires !has_nulls(). Use first_piece() when the C API should see the prefix.
        [[nodiscard]] constexpr const Char* c_str() const noexcept { return data(); }
        [[nodiscard]] constexpr bool has_nulls() const noexcept { return text_.contains(Char{}); }

        [[nodiscard]] constexpr BasicCStringView first_piece() const noexcept {
            return BasicCStringView{text_.substr(0uz, text_.find(Char{}))};
        }

        [[nodiscard]] constexpr BasicCStringView substr(const std::size_t pos = 0uz) const {
            return BasicCStringView{text_.substr(pos)};
        }

        [[nodiscard]] constexpr View substr(const std::size_t pos, const std::size_t count) const {
            return text_.substr(pos, count);
        }

        constexpr void remove_prefix(const std::size_t count) noexcept { text_.remove_prefix(count); }

    private:
        constexpr explicit BasicCStringView(const View text) noexcept : text_{text} {}

        static constexpr Char terminator_{};
        View text_{&terminator_, 0uz};
    };

    using CStringView = BasicCStringView<char>;
    using WCStringView = BasicCStringView<wchar_t>;
    using U8CStringView = BasicCStringView<char8_t>;
    using U16CStringView = BasicCStringView<char16_t>;
    using U32CStringView = BasicCStringView<char32_t>;

    namespace literals {
        [[nodiscard]] consteval CStringView operator""_csv(const char* text, const std::size_t size) noexcept {
            return {text, size};
        }

        [[nodiscard]] consteval WCStringView operator""_csv(const wchar_t* text, const std::size_t size) noexcept {
            return {text, size};
        }

        [[nodiscard]] consteval U8CStringView operator""_csv(const char8_t* text, const std::size_t size) noexcept {
            return {text, size};
        }

        [[nodiscard]] consteval U16CStringView operator""_csv(const char16_t* text, const std::size_t size) noexcept {
            return {text, size};
        }

        [[nodiscard]] consteval U32CStringView operator""_csv(const char32_t* text, const std::size_t size) noexcept {
            return {text, size};
        }
    }
}

template<typename Char, typename Traits>
inline constexpr bool std::ranges::enable_view<crystal::BasicCStringView<Char, Traits>> = true;

template<typename Char, typename Traits>
inline constexpr bool std::ranges::enable_borrowed_range<crystal::BasicCStringView<Char, Traits>> = true;
