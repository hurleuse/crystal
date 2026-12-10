#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <meta>
#include <ranges>
#include <span>
#include <string_view>
#include <type_traits>

#include "core/error.hpp"
#include "core/module.hpp"
#include "core/ranges.hpp"
#include "core/reflect.hpp"

namespace crystal::component {
    // A component is a struct that registers itself by deriving from Registered. It is made of facets, which are
    // nested structs named after a kind of entry (hooks, commands, ...), and of static functions named after the stage
    // they run at. What facets and stages there are is the mod's choice, written down once as its plan.
    //
    // A facet is any type with install<Entries>(), which is called with the nested struct at the facet's stage. These
    // build the usual ones out of what happens to each static function of that struct.
    template<auto Install>
    struct ForEachEntry {
        template<typename Entries>
        static void install() {
            template for (constexpr auto entry : reflect::functions<Entries>) {
                Install.template operator()<entry>();
            }
        }
    };

    template<std::meta::info Register>
    struct RegisteredBy : ForEachEntry<[]<std::meta::info Entry> {
        template [: Register :]<&[: Entry :]>(std::define_static_string(std::meta::identifier_of(Entry)));
    }> {};

    template<auto& Registry>
    struct AppendedTo : ForEachEntry<[]<std::meta::info Entry> {
        Registry.push_back(&[: Entry :]);
    }> {};

    template<auto& Registry>
    struct KeyedInto : ForEachEntry<[]<std::meta::info Entry> {
        using Key = std::remove_cvref_t<decltype(Registry)>::key_type;
        constexpr auto name = std::meta::identifier_of(Entry);
        constexpr auto key = reflect::enum_value<Key>(name);
        static_assert(key.has_value(), "a keyed entry must match an enumerator");

        auto& slot = Registry[*key];
        if (slot) {
            panic("component key {} is already registered", name);
        }
        slot = &[: Entry :];
    }> {};

    template<reflect::Enumeration Stage>
    struct Facet {
        std::string_view name;
        Stage installed;
    };

    // A plan is a struct with
    //   Stage    the enumeration of the mod's stages
    //   facets   the namespace that holds the mod's facet types, each under the name components nest it by
    //   order    a Facet for each of them, with the stage it is installed at, in the order a component declares them
    template<typename P>
    concept Plan = reflect::Enumeration<typename P::Stage> and requires {
        { P::facets } -> std::convertible_to<std::meta::info>;
        { std::span<const Facet<typename P::Stage>>{P::order} };
    };

    template<typename T, typename Stage>
    consteval bool declared_in_order(const std::span<const Facet<Stage>> order) {
        const auto placed = [](const std::meta::info member) {
            return std::meta::has_identifier(member)
                and (std::meta::is_function(member) or (std::meta::is_type(member) and not std::meta::is_type_alias(member)));
        };
        const auto rank = [&](const std::meta::info member) {
            const auto place = std::meta::is_type(member)
                ? std::ranges::find(order, std::meta::identifier_of(member), &Facet<Stage>::name)
                : order.end();

            return std::ranges::distance(order.begin(), place);
        };

        return std::ranges::is_sorted(
            std::meta::members_of(^^T, std::meta::access_context::unchecked()) | std::views::filter(placed),
            {},
            rank
        );
    }

    struct Entry {
        void (*install)(std::size_t stage);
        void (*run)(std::size_t stage);
    };

    template<Plan P, typename T>
    class Registered {
        static void install_facets(const std::size_t stage) {
            using Stage = P::Stage;

            static_assert(
                declared_in_order<T, Stage>(P::order),
                "a component declares its facets in the order of the plan, then its stage functions"
            );

            template for (constexpr auto nested : reflect::nested_types<T>) {
                constexpr auto planned = P::order | find(std::meta::identifier_of(nested), &Facet<Stage>::name);
                static_assert(planned.has_value(), "every struct nested in a component is named after a facet of the plan");
                constexpr auto facet = reflect::member_named(P::facets, std::meta::identifier_of(nested));
                static_assert(facet.has_value(), "a component includes the header of every facet it has");

                if (stage == static_cast<std::size_t>(planned->installed)) {
                    using Installer = typename [: *facet :];

                    Installer::template install<typename [: nested :]>();
                }
            }
        }

        static void run_functions(const std::size_t stage) {
            using Stage = P::Stage;

            template for (constexpr auto function : reflect::functions<T>) {
                constexpr auto handled = reflect::enum_value<Stage>(std::meta::identifier_of(function));
                static_assert(handled.has_value(), "every static function of a component is named after a stage");

                if (stage == static_cast<std::size_t>(*handled)) {
                    [: function :]();
                }
            }
        }

        [[gnu::used, gnu::section(".crystal")]] static constinit inline const Entry registered{
            .install = install_facets,
            .run = run_functions,
        };
    };

    // Runs one stage of every component linked into the executable: first every facet the plan installs at it, then
    // every function named after it, so a stage function finds the entries of all components in place. All the
    // components of an executable follow one plan.
    template<reflect::Enumeration Stage>
    void run(const Stage stage) {
        const auto components = Module::self().entries<Entry>(".crystal");

        for (const auto& [install, _] : components) {
            install(static_cast<std::size_t>(stage));
        }

        for (const auto& [_, run_functions] : components) {
            run_functions(static_cast<std::size_t>(stage));
        }
    }
}
