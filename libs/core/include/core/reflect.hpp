#pragma once

#include <algorithm>
#include <array>
#include <charconv>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <meta>
#include <optional>
#include <ranges>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "core/ranges.hpp"

namespace crystal::reflect {
    template<typename E>
    concept Enumeration = std::is_enum_v<E>;

    template<typename T, std::meta::info Template>
    concept SpecializationOf = std::meta::has_template_arguments(std::meta::dealias(std::meta::remove_cvref(^^T)))
        and std::meta::template_of(std::meta::dealias(std::meta::remove_cvref(^^T))) == Template;

    [[nodiscard]] consteval std::optional<std::meta::info> member_named(
        const std::meta::info owner,
        const std::string_view name
    ) {
        return std::meta::members_of(owner, std::meta::access_context::unchecked())
            | find_if([name](const std::meta::info member) {
                return std::meta::has_identifier(member) and std::meta::identifier_of(member) == name;
            });
    }

    template<typename T>
    inline constexpr auto fields = std::define_static_array(
        std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::unchecked())
    );

    template<typename T, auto Keep>
    inline constexpr auto named_members = std::define_static_array(
        std::meta::members_of(^^T, std::meta::access_context::unchecked())
            | std::views::filter([](const std::meta::info member) {
                return std::meta::has_identifier(member) and Keep(member);
            })
    );

    template<typename T>
    inline constexpr auto functions = named_members<T, [](const std::meta::info member) {
        return std::meta::is_function(member) or std::meta::is_function_template(member);
    }>;

    template<typename T>
    inline constexpr auto nested_types = named_members<T, [](const std::meta::info member) {
        return std::meta::is_type(member) and not std::meta::is_type_alias(member);
    }>;

    template<typename T>
    [[nodiscard]] consteval std::optional<T> annotation_of(const std::meta::info item) {
        const auto found = std::meta::annotations_of_with_type(item, ^^T);

        return found.empty() ? std::nullopt : std::optional{std::meta::extract<T>(found.front())};
    }

    template<Enumeration E>
    using Named = std::pair<E, std::string_view>;

    template<Enumeration E>
    inline constexpr auto enumerators = std::define_static_array(
        std::meta::enumerators_of(^^E) | std::views::transform([](const std::meta::info member) {
            return std::meta::extract<E>(member);
        })
    );

    template<Enumeration E>
    inline constexpr auto named_enumerators = [] consteval {
        std::array<Named<E>, enumerators<E>.size()> entries{};
        std::ranges::transform(std::meta::enumerators_of(^^E), entries.begin(), [](const std::meta::info member) {
            return Named<E>{std::meta::extract<E>(member), std::meta::identifier_of(member)};
        });

        return entries;
    }();

    template<Enumeration E>
    [[nodiscard]] constexpr std::optional<std::string_view> enum_name(const E value) {
        return (named_enumerators<E> | find(value, &Named<E>::first)).transform(&Named<E>::second);
    }

    template<Enumeration E>
    [[nodiscard]] constexpr std::optional<E> enum_value(const std::string_view name) {
        return (named_enumerators<E> | find(name, &Named<E>::second)).transform(&Named<E>::first);
    }

    template<Enumeration E>
    inline constexpr bool indexed = std::ranges::equal(
        enumerators<E>,
        std::views::iota(0uz, enumerators<E>.size()) | std::views::transform([](const std::size_t index) {
            return static_cast<E>(index);
        })
    );

    template<Enumeration E>
    inline constexpr auto slots = [] consteval {
        if (enumerators<E>.empty()) {
            return 0uz;
        }

        static_assert(std::ranges::all_of(enumerators<E>, [](const E key) {
            const auto value = std::to_underlying(key);
            if constexpr (std::is_signed_v<decltype(value)>) {
                if (value < 0) {
                    return false;
                }
            }

            return static_cast<std::uintmax_t>(value) < std::numeric_limits<std::size_t>::max();
        }), "EnumArray keys must be nonnegative indices");

        return static_cast<std::size_t>(std::to_underlying(std::ranges::max(enumerators<E>))) + 1uz;
    }();

    [[noreturn]] void invalid_enum_index(std::size_t index, std::size_t slots);

    template<Enumeration E, typename T>
    struct EnumArray : std::array<T, slots<E>> {
        using key_type = E;

        [[nodiscard]] constexpr auto& operator[](this auto& self, const E key) {
            const auto index = static_cast<std::size_t>(std::to_underlying(key));
            if (index >= self.size()) {
                invalid_enum_index(index, self.size());
            }

            return self.data()[index];
        }

        [[nodiscard]] constexpr auto entries(this auto& self) requires indexed<E> {
            return std::views::zip(enumerators<E>, self);
        }
    };

    template<typename T, typename Visit>
    constexpr void for_each_field(Visit&& visit) {
        template for (constexpr auto field : fields<T>) {
            visit.template operator()<field>();
        }
    }

    template<typename T, typename Map>
    [[nodiscard]] constexpr auto map_fields(Map&& transform_field) {
        static constexpr auto [...index] = std::make_index_sequence<fields<T>.size()>{};

        return std::array{transform_field.template operator()<fields<T>[index]>()...};
    }

    template<typename T>
    [[nodiscard]] constexpr auto member_values(const T& object) {
        return map_fields<T>([&object]<std::meta::info Field> {
            return object.[: Field :];
        });
    }

    template<typename T, typename Visit>
    constexpr void visit_members(T&& object, Visit&& visit) {
        template for (constexpr auto member : fields<std::remove_cvref_t<T>>) {
            visit.template operator()<member>(std::forward<T>(object).[: member :]);
        }
    }

    template<Enumeration E, typename Members>
    [[nodiscard]] constexpr E flags_set_in(const Members& members) {
        std::underlying_type_t<E> bits{};
        visit_members(members, [&bits]<std::meta::info Field>(const auto& enabled) {
            constexpr auto flag = std::to_underlying(enum_value<E>(std::meta::identifier_of(Field)).value());
            if (enabled) {
                bits |= flag;
            }
        });

        return static_cast<E>(bits);
    }

    template<std::meta::info... Path>
    [[nodiscard]] constexpr auto& field_at(auto& root) {
        return (root .* ... .* &[: Path :]);
    }

    [[nodiscard]] consteval std::vector<std::vector<std::meta::info>> paths_between(
        const std::meta::info whole,
        const std::meta::info part,
        std::vector<std::meta::info>& active
    ) {
        const auto type = std::meta::dealias(whole);

        if (type == std::meta::dealias(part)) {
            return {{}};
        }

        if (not std::meta::is_class_type(type) or not std::meta::is_complete_type(type)
            or std::ranges::contains(active, type)) {
            return {};
        }

        const auto steps = std::meta::has_template_arguments(type)
            ? std::meta::template_arguments_of(type)
                | std::views::filter(std::meta::is_type)
                | std::ranges::to<std::vector>()
            : std::meta::nonstatic_data_members_of(type, std::meta::access_context::unchecked());
        std::vector<std::vector<std::meta::info>> found{};
        active.push_back(type);

        for (const auto step : steps) {
            const auto inner = std::meta::is_type(step) ? step : std::meta::type_of(step);

            for (auto& path : paths_between(std::meta::remove_cv(inner), part, active)) {
                path.insert(path.begin(), step);
                found.push_back(std::move(path));
            }
        }
        active.pop_back();

        return found;
    }

    template<typename Whole, typename Part>
    inline constexpr auto member_path = [] consteval -> std::optional<std::span<const std::meta::info>> {
        std::vector<std::meta::info> active{};
        const auto paths = paths_between(^^Whole, ^^Part, active);
        if (paths.size() != 1uz or std::ranges::any_of(paths.front(), std::meta::is_type)) {
            return std::nullopt;
        }

        return std::define_static_array(paths.front());
    }();

    template<typename Part, typename Whole>
    concept PartOf = member_path<Whole, Part>.has_value();

    template<typename Whole, PartOf<Whole> Part, typename Visit>
    constexpr decltype(auto) with_path(Visit&& visit) {
        static constexpr auto path = *member_path<Whole, Part>;
        [[maybe_unused]] static constexpr auto [...step] = std::make_index_sequence<path.size()>{};

        return std::forward<Visit>(visit).template operator()<path[step]...>();
    }

    template<typename Part, typename Whole>
        requires PartOf<Part, std::remove_const_t<Whole>>
    [[nodiscard]] constexpr auto& part(Whole& whole) {
        return with_path<std::remove_const_t<Whole>, Part>([&]<std::meta::info... Path> -> auto& {
            return field_at<Path...>(whole);
        });
    }
}

template<crystal::reflect::Enumeration E>
    requires (not std::same_as<E, std::byte>)
struct std::formatter<E> : std::formatter<std::string_view> {
    std::format_context::iterator format(const E value, std::format_context& context) const {
        if (const auto name = crystal::reflect::enum_name(value)) {
            return std::formatter<std::string_view>::format(*name, context);
        }

        std::array<char, std::numeric_limits<std::underlying_type_t<E>>::digits10 + 2> digits{};
        const auto [end, _] = std::to_chars(digits.data(), digits.data() + digits.size(), std::to_underlying(value));

        return std::formatter<std::string_view>::format({digits.data(), end}, context);
    }
};
