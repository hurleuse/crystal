#include <array>
#include <concepts>
#include <cstddef>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "core/cstring_view.hpp"
#include "core/text.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        using namespace literals;

        static_assert("a\0b"_csv.size() == 3uz and "a\0b"_csv.first_piece() == "a");
        static_assert(u8"x"_csv[1] == u8'\0' and u"x"_csv[1] == u'\0' and U"x"_csv[1] == U'\0');
        static_assert(L"x"_csv[1] == L'\0');
        static_assert(std::ranges::contiguous_range<CStringView> and std::ranges::borrowed_range<CStringView>);
        static_assert(std::ranges::view<CStringView> and std::is_trivially_copyable_v<CStringView>);
        static_assert(not std::constructible_from<CStringView, std::string_view>);
        static_assert(not std::constructible_from<CStringView, std::nullptr_t>);
        static_assert(not std::constructible_from<CStringView, std::string&&>);
        static_assert(std::convertible_to<const std::string&, CStringView>);
        static_assert(std::convertible_to<CStringView, std::string_view>);
        static_assert(CStringView{}.empty() and *CStringView{}.c_str() == '\0');
        constexpr auto saved = CStringView::static_copy(std::string{"a generated "} + "string");
        static_assert(saved == "a generated string" and saved.data()[saved.size()] == '\0');
        static_assert(saved[saved.size()] == '\0' and saved.at(saved.size()) == '\0');
        static_assert(saved.terminated().size() == saved.size() + 1uz);
        static_assert(std::same_as<decltype(CStringView{}.substr(0uz, 1uz)), std::string_view>);
        template<typename Buffer>
        concept CanViewBuffer = requires(Buffer&& buffer) { CStringView::from_terminated(std::forward<Buffer>(buffer)); };

        template<typename View>
        concept CanViewTemporaryArray = requires { View::from_terminated({{'x', '\0'}}); };

        constexpr std::array unterminated{'x'};
        static_assert(not CStringView::from_terminated(std::span<const char>{}));
        static_assert(not CStringView::from_terminated(unterminated));
        static_assert(not CanViewTemporaryArray<CStringView>);
        static_assert(not CanViewBuffer<std::array<char, 2>> and CanViewBuffer<std::span<char>>);

        static_assert([] {
            const std::wstring owner{L"one\0two", 7uz};
            WCStringView text{owner};
            const auto first = text.first_piece();
            text.remove_prefix(4uz);

            return WCStringView{owner}.has_nulls() and first.size() == 3uz and first.c_str() == owner.data()
                and std::wstring_view{text} == L"two" and *text.substr(3uz).c_str() == L'\0';
        }());

        static_assert([] {
            std::array<char, 4> buffer{};
            const auto text = copy_terminated(buffer, std::string_view{"a\0bc", 4uz});

            return text.size() == 3uz and text.data() == buffer.data() and text.has_nulls()
                and std::string_view{text.substr(2uz)} == "b" and text.data()[text.size()] == '\0';
        }());

        static_assert([] {
            std::array<char, 1> buffer{'x'};

            return copy_terminated({}, "discarded").empty() and copy_terminated(buffer, "x").empty()
                and buffer.front() == '\0';
        }());

        static_assert([] {
            char buffer[] = "abcdef";
            const auto text = copy_terminated(std::span{buffer}.subspan(1uz), std::string_view{buffer, 5uz});

            return text == "abcde" and std::string_view{buffer} == "aabcde";
        }());
    }
}
