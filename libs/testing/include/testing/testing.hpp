#pragma once

#include <format>
#include <functional>
#include <meta>
#include <optional>
#include <string>
#include <string_view>

#include "core/error.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"

namespace crystal::testing {
    // On a case, [[=testing::Panics{"text"}]]: the case passes by panicking with a message that contains the text,
    // and fails by returning. <tests> --unguarded Suite.case runs such a case in this process, to debug it.
    struct Panics {
        const char* message;

        consteval Panics(const std::string_view text) : message{std::define_static_string(text)} {}
    };

    using Case = void (*)();
    using Visitor = std::function_ref<
        void(std::string_view suite, std::string_view name, Case run, std::optional<std::string_view> panic)
    >;
    using Visit = void (*)(Visitor);

    // Every static function of a suite is a case, and a case fails by panicking. Each case runs in a process of its
    // own and starts with an empty data folder (files::root()): <tests> --list names them, <tests> Suite.case runs
    // one and <tests> alone runs them all.
    template<typename T>
    class Suite {
        static void visit(const Visitor visitor) {
            template for (constexpr auto member : reflect::functions<T>) {
                constexpr auto panics = reflect::annotation_of<Panics>(member);

                visitor(
                    std::meta::identifier_of(^^T),
                    std::meta::identifier_of(member),
                    &[: member :],
                    panics.transform([](const Panics& expected) {
                        return std::string_view{expected.message};
                    })
                );
            }
        }

        [[gnu::used, gnu::section(".tests")]] static constinit inline const Visit registered = visit;
    };

    template<typename T>
    [[nodiscard]] std::string shown(const T& value) {
        if constexpr (std::formattable<T, char>) {
            return formatted("{}", value);
        } else {
            return "a value that has no text form";
        }
    }

    void expect(bool held, std::string_view claim);

    template<typename Actual, typename Expected>
    void expect_equal(const Actual& actual, const Expected& expected) {
        if (not (actual == expected)) {
            panic("expected {}, got {}", shown(expected), shown(actual));
        }
    }
}
