#pragma once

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
    inline constexpr auto slots = static_cast<std::size_t>(std::to_underlying(std::ranges::max(enumerators<E>))) + 1uz;

    template<Enumeration E, typename T>
    struct EnumArray : std::array<T, slots<E>> {
        using key_type = E;

        [[nodiscard]] constexpr auto& operator[](this auto& self, const E key) {
            return self.data()[std::to_underlying(key)];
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

    template<Enumeration E, typename Members>
    [[nodiscard]] constexpr E flags_set_in(const Members& members) {
        const auto bits = map_fields<Members>([&members]<std::meta::info Field> {
            constexpr auto flag = std::to_underlying(enum_value<E>(std::meta::identifier_of(Field)).value());

            return members.[: Field :] ? flag : decltype(flag){};
        });

        return static_cast<E>(std::ranges::fold_left(bits, std::underlying_type_t<E>{}, std::bit_or{}));
    }

    template<std::meta::info... Path>
    [[nodiscard]] constexpr auto& field_at(auto& root) {
        return (root .* ... .* &[: Path :]);
    }

    [[nodiscard]] consteval std::vector<std::vector<std::meta::info>> paths_between(
        const std::meta::info whole,
        const std::meta::info part
    ) {
        const auto type = std::meta::dealias(whole);

        if (type == std::meta::dealias(part)) {
            return {{}};
        }

        if (not std::meta::is_class_type(type)) {
            return {};
        }

        const auto steps = std::meta::has_template_arguments(type)
            ? std::meta::template_arguments_of(type)
                | std::views::filter(std::meta::is_type)
                | std::ranges::to<std::vector>()
            : std::meta::nonstatic_data_members_of(type, std::meta::access_context::unchecked());
        std::vector<std::vector<std::meta::info>> found{};

        for (const auto step : steps) {
            const auto inner = std::meta::is_type(step) ? step : std::meta::type_of(step);

            for (auto& path : paths_between(std::meta::remove_cv(inner), part)) {
                path.insert(path.begin(), step);
                found.push_back(std::move(path));
            }
        }

        return found;
    }

    template<typename Part, typename Whole>
    concept PartOf = paths_between(^^Whole, ^^Part).size() == 1uz
        and std::ranges::none_of(paths_between(^^Whole, ^^Part).front(), std::meta::is_type);

    template<typename Whole, PartOf<Whole> Part, typename Visit>
    constexpr decltype(auto) with_path(Visit&& visit) {
        static constexpr auto path = std::define_static_array(paths_between(^^Whole, ^^Part).front());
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
