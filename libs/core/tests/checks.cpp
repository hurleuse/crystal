#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/bytes.hpp"
#include "core/ranges.hpp"
#include "core/reflect.hpp"
#include "core/scheduler.hpp"
#include "core/text.hpp"
#include "core/vector.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        enum class Indexed {
            zero,
            one,
        };

        enum class Sparse {
            two = 2,
            one = 1,
        };

        struct Leaf {};

        enum class Empty {};

        struct Node {
            std::unique_ptr<Node> next;
            int value;
        };

        struct Tree {
            Leaf leaf;
            std::optional<int> count;
            std::vector<double> scattered;
            double loose;
        };

        enum class Surface : std::uint32_t {
            solid = 1u,
            wet = 4u,
        };

        struct SurfaceFlags {
            bool solid;
            bool wet;
        };

        constexpr int pointed{};
        constexpr std::array<const int*, 3> pointers{&pointed, nullptr, &pointed};
        constexpr std::array counted{3, 2, 0, 9};
        constexpr std::array<float, 4> components{1.0f, 2.0f, 3.0f, 4.0f};

        constexpr reflect::EnumArray<Indexed, int> indexed_array{{4, 5}};

        static_assert(indexed_array[Indexed::one] == 5 and indexed_array.entries().size() == 2uz);
        static_assert(reflect::indexed<Indexed> and not reflect::indexed<Sparse> and reflect::slots<Sparse> == 3uz);
        static_assert(reflect::enum_name(Sparse::one) == "one" and not reflect::enum_name(Sparse{3}));
        static_assert(reflect::enum_value<Sparse>("two") == Sparse::two and not reflect::enum_value<Sparse>("three"));
        static_assert(reflect::PartOf<Leaf, Tree> and reflect::PartOf<std::optional<int>, Tree>);
        static_assert(not reflect::PartOf<int, Tree> and not reflect::PartOf<double, Tree>);
        static_assert(reflect::PartOf<int, Node> and not reflect::PartOf<Leaf, Node>);
        static_assert(reflect::EnumArray<Empty, int>{}.empty());
        static_assert(reflect::flags_set_in<Surface>(Leaf{}) == Surface{});

        static_assert(titled("load_on_spawn") == "Load on Spawn" and titled("of__view") == "Of View");
        static_assert(titled("ads_zoom_fov_", std::array<std::string_view, 2>{"ads", "fov"}) == "ADS Zoom FOV");
        static_assert(trimmed("  cg_fov 90 \n") == "cg_fov 90" and trimmed("   ").empty());
        static_assert(leading_words("knife_iw6_x", 2uz) == "knife_iw6" and leading_words("a_b", 3uz) == "a_b");
        static_assert(from_decimal<int>("42") == 42 and not from_decimal<int>("4x") and begins_decimal<int>("-"));
        static_assert(begins_decimal<int>("2147483647") and not begins_decimal<int>("2147483648"));
        static_assert(leading_words("a_b", 0uz).empty() and not mentions("a", " x  y "));
        static_assert(split_once("a:b:c", ':') == std::pair<std::string_view, std::string_view>{"a", "b:c"});
        static_assert(not split_once("", ':') and split_once(":", ':')->second.empty());

        static_assert(reflect::flags_set_in<Surface>(SurfaceFlags{true, true}) == Surface{5u});
        static_assert(reflect::flags_set_in<Surface>(SurfaceFlags{false, true}) == Surface::wet);

        static_assert(mentions("frag grenade", "smoke grenade") and not mentions("frag", "smoke flash"));
        static_assert(elided("abcdef", 3uz) == "abc..." and elided("abc", 3uz) == "abc");
        static_assert(iequals("FoV", "fov") and istarts_with("Give all", "give") and icontains("cg_FOV", "fov"));
        static_assert(decimal(-42) == "-42" and (std::array<std::string_view, 2>{"a", "b"} | joined(", ")) == "a, b");

        static_assert([] {
            std::array<char, 4> buffer{'x', 'x', 'x', 'x'};
            copy_terminated(buffer, "abcdef");

            return std::string_view{buffer.data()} == "abc";
        }());

        static_assert(one_of(2, 1, 2) and not one_of(3, 1, 2) and between(2, 1, 3) and not between(4, 1, 3));
        static_assert((counted | find(2)) == 2 and not (counted | find(7)) and (counted | index_of(9)) == 3uz);
        static_assert(std::same_as<decltype(std::vector<bool>{true} | find(true)), std::optional<bool>>);
        static_assert((std::vector<bool>{false, true} | find(true)) == true);
        static_assert([] {
            std::array names{std::string(40uz, 'a')};
            const auto found = names | std::views::filter([](const auto&) { return true; }) | find(names.front());

            return found == names.front() and names.front().size() == 40uz;
        }());
        static_assert([] {
            std::array values{std::make_unique<int>(8)};

            return **(std::move(values) | find_if([](const auto& value) { return *value == 8; })) == 8;
        }());
        static_assert(std::ranges::distance(pointers | non_null) == 2);
        static_assert(std::ranges::equal(until_zero(counted.data()), std::array{3, 2}));

        static_assert(with_bits(0b1111'1111u, BitField{4uz, 3uz}, 0b010u) == 0b1010'1111u);
        static_assert(bits_at(0xffu, BitField{0uz, 32uz}) == 0xffu);
        static_assert(not UnsignedWord<const bool>);
        static_assert(bits_at(std::uint64_t{42}, BitField{0uz, 64uz}) == 42u);
        static_assert(with_bits(std::uint8_t{1}, BitField{7uz, 1uz}, std::uint8_t{255}) == 129u);
        static_assert(with_bits(42u, BitField{32uz, 0uz}, 99u) == 42u);
        static_assert([] {
            std::array<std::byte, 4> bytes{};
            std::span<std::byte> writer{bytes};
            if (not write_word<std::endian::big>(writer, std::uint16_t{0x1234})
                or write_word(writer, std::uint32_t{0})
                or not write_word(writer, std::uint16_t{0x5678})) {
                return false;
            }

            std::span<const std::byte> reader{bytes};
            return bytes == std::array{std::byte{0x12}, std::byte{0x34}, std::byte{0x78}, std::byte{0x56}}
                and read_word<std::uint16_t, std::endian::big>(reader) == 0x1234
                and read_word<std::uint16_t>(reader) == 0x5678 and not read_word<std::uint8_t>(reader)
                and reader.empty() and writer.empty();
        }());
        static_assert(bits_at(0b1010'1111u, BitField{4uz, 3uz}) == 0b010u and has_bit(0b100u, 2uz) and not has_bit(0b100u, 1uz));
        static_assert(any_set<Surface::wet>(Surface{5u}) and not any_set<Surface::wet>(Surface::solid));
        static_assert(with_flag(Surface::solid, Surface::wet) == Surface{5u} and with_flag(Surface{5u}, Surface::wet, false) == Surface::solid);

        static_assert(vector_at(components.data()) == Vector{1.0f, 2.0f, 3.0f});
        static_assert(Vector{1.0f, 2.0f, 3.0f} + Vector{1.0f, 1.0f, 1.0f} == Vector{2.0f, 3.0f, 4.0f});
        static_assert(Vector{1.0f, 2.0f, 3.0f} - Vector{1.0f, 1.0f, 1.0f} == Vector{0.0f, 1.0f, 2.0f});
        static_assert(Vector{1.0f, 2.0f, 3.0f} * 2.0f == Vector{2.0f, 4.0f, 6.0f} and Vector{2.0f, 4.0f, 6.0f} / 2.0f == Vector{1.0f, 2.0f, 3.0f});
        static_assert(dot(Vector{1.0f, 2.0f, 3.0f}, Vector{4.0f, 5.0f, 6.0f}) == 32.0f);
        static_assert(length(Vector{3.0f, 4.0f, 0.0f}) == 5.0f and planar_length(Vector{3.0f, 4.0f, 12.0f}) == 5.0f);
        static_assert(planar(Vector{1.0f, 2.0f, 3.0f}) == Vector{1.0f, 2.0f, 0.0f});
        static_assert(between(degrees_between(Vector{1.0f, 0.0f, 0.0f}, Vector{0.0f, 2.0f, 0.0f}), 89.999f, 90.001f));

        template<typename Queue>
        concept PostsUnderATemporary = requires(Queue& queue) {
            queue.once(scheduler::Task{}, scheduler::Duration{}, scheduler::Scope{});
        };

        static_assert(not PostsUnderATemporary<scheduler::Queue>);
    }
}
