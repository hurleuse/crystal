#pragma once

namespace crystal::dvar {
    using Type = game::DvarType;
    using Flags = game::DvarFlags;

    template<Type Kind>
    inline constexpr auto value_of = *reflect::member_named(^^game::DvarValue, *reflect::enum_name(Kind));

    template<Type Kind>
    inline constexpr auto limits_of = *reflect::member_named(^^game::DvarLimits, *reflect::enum_name(Kind));

    template<typename T>
    inline constexpr auto slot_of = reflect::fields<game::DvarValue>
        | find_if([](const std::meta::info member) {
            return std::meta::dealias(std::meta::type_of(member)) == std::meta::dealias(^^T);
        });

    template<typename T>
    concept Held = slot_of<T>.has_value();

    template<Type Kind>
    struct Definition {
        Flags& flags;
        typename [: std::meta::type_of(value_of<Kind>) :]& value;
        typename [: std::meta::type_of(limits_of<Kind>) :]& limits;
    };

    struct Description {
        std::string value;
        std::string reset;
        std::string domain;
    };

    using Patch = std::move_only_function<void(Type, Flags&, game::DvarValue&, game::DvarLimits&) const>;

    inline std::vector<std::pair<std::string_view, Patch>> overrides{};

    [[nodiscard]] inline const game::Dvar& at(const char* const name) {
        return *checked<NonNull>(game::dvar_find_var, name);
    }

    [[nodiscard]] inline std::vector<const game::Dvar*> all() {
        std::vector<const game::Dvar*> found{};

        game::dvar_for_each(
            [](const game::Dvar* const entry, void* const list) -> void {
                static_cast<std::vector<const game::Dvar*>*>(list)->push_back(entry);
            },
            &found
        );

        return found;
    }

    template<typename T>
    [[nodiscard]] std::string range_text(const game::DvarRange<T>& range) {
        const auto& [min, max] = range;
        const auto unbounded = min <= std::numeric_limits<T>::lowest() and max >= std::numeric_limits<T>::max();

        return unbounded ? "any" : formatted("{} to {}", min, max);
    }

    [[nodiscard]] inline std::string domain_text(const game::Dvar& dvar) {
        using enum Type;
        const auto& domain = dvar.domain;

        switch (dvar.type) {
            case boolean:
                return "0 or 1";
            case integer:
                return range_text(domain.integer);
            case floating:
            case vec2:
            case vec3:
            case vec4:
                return range_text(domain.floating);
            case enumeration:
                return std::span{domain.enumeration.strings, static_cast<std::size_t>(domain.enumeration.count)}
                    | joined(", ");
            case string:
                return "text";
            case color:
            case vec3_color:
                return "color";
        }

        panic("dvar '{}' has unknown type {}", dvar.name, std::to_underlying(dvar.type));
    }

    [[nodiscard]] inline Description description(const game::Dvar& dvar) {
        return {
            .value = game::dvar_displayable_value(&dvar),
            .reset = game::dvar_value_to_string(&dvar, dvar.reset),
            .domain = domain_text(dvar),
        };
    }

    template<Held T>
    [[nodiscard]] T get(const game::Dvar& dvar) {
        return dvar.current.[: *slot_of<T> :];
    }

    template<Held T>
    void set(const game::Dvar& dvar, const T value) {
        game::DvarValue packed{};
        packed.[: *slot_of<T> :] = value;
        game::dvar_set_variant(&dvar, packed, game::DvarSetSource::internal);
    }

    template<Held T>
    void keep(const game::Dvar& dvar, const T wanted) {
        if (get<T>(dvar) != wanted) {
            set(dvar, wanted);
        }
    }

    template<auto Edit>
    void override(const std::string_view name) {
        static constexpr auto kind = []<Type Kind>(void (*)(Definition<Kind>&)) {
            return Kind;
        }(Edit);

        overrides.emplace_back(name, [name](const Type type, Flags& flags, auto& value, auto& limits) {
            if (type != kind) {
                panic("dvar '{}' is registered as {}, not {}", name, type, kind);
            }

            Definition<kind> definition{flags, value.[: value_of<kind> :], limits.[: limits_of<kind> :]};
            Edit(definition);
        });
    }
}

namespace crystal::facets {
    struct Dvars : component::RegisteredBy<^^dvar::override> {};
}
