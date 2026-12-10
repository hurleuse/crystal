#pragma once

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <meta>
#include <safetyhook.hpp>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "core/bytes.hpp"
#include "core/error.hpp"
#include "core/guarded.hpp"
#include "core/reflect.hpp"
#include "memory/address.hpp"
#include "memory/patch.hpp"

namespace crystal::memory {
    // One call instruction, and the function it calls.
    template<typename F>
    struct Call {
        using Target = F;

        Address site;
        Symbol<F> callee;
    };

    using Register = std::uintptr_t safetyhook::Context::*;

    // Where a value is when execution reaches an instruction: in a register, or in memory at an offset from one.
    struct Operand {
        Register base;
        std::ptrdiff_t offset;
        bool indirect;

        constexpr Operand(const Register held) : base{held}, offset{}, indirect{} {}

        constexpr Operand(const Register pointer, const std::ptrdiff_t displacement)
            : base{pointer}, offset{displacement}, indirect{true} {}
    };

    // An instruction in the middle of a function, and the values a handler placed there is given.
    template<typename... Types>
    struct Mid {
        template<std::size_t Index>
        using Type = Types...[Index];

        Address address;
        std::array<Operand, sizeof...(Types)> operands;
    };

    // A place in the code has one handler, whatever kind of detour put it there. A second one is a mistake in the mod
    // that would otherwise show as a handler that never runs, or runs twice.
    inline void claim(const Address place) {
        static Guarded<std::vector<std::uintptr_t>> claimed{};

        const auto first = claimed.with([place](std::vector<std::uintptr_t>& places) {
            if (std::ranges::contains(places, place.address)) {
                return false;
            }

            places.push_back(place.address);

            return true;
        });

        if (not first) {
            panic("{} is hooked twice", place);
        }
    }

    template<auto Target>
    inline SafetyHookInline hooked{};

    template<auto Target, typename F = decltype(Target)::Target>
    struct Original;

    // What a handler is given first: the code it stands in front of, called with the arguments it was called with
    // (next()) or with others (next(...)).
    template<auto Target, typename R, typename... Args>
    struct Original<Target, R(Args...)> {
        std::tuple<Args&...> arguments;

        static R call(Args... args) {
            if constexpr (reflect::SpecializationOf<decltype(Target), ^^Call>) {
                return Target.callee(args...);
            } else {
                return hooked<Target>.template unsafe_call<R>(args...);
            }
        }

        R operator()() const {
            return std::apply(call, arguments);
        }

        R operator()(Args... args) const requires (sizeof...(Args) > 0uz) {
            return call(args...);
        }

        template<typename Handler>
        static R (*thunk(Handler&& handler))(Args...) {
            using Stored = std::decay_t<Handler>;
            static Stored stored{std::forward<Handler>(handler)};

            return [](Args... args) static -> R {
                const Original next{.arguments = std::tie(args...)};

                if constexpr (std::invocable<Stored&, Original, Args...>) {
                    return stored(next, args...);
                } else {
                    return stored(next);
                }
            };
        }
    };

    template<auto Target>
    inline constexpr auto original = Original<Target>::call;

    template<auto Target, typename Handler>
    auto* destination(Handler&& handler) {
        if constexpr (std::is_pointer_v<std::decay_t<Handler>>) {
            return static_cast<decltype(Target)::Target*>(handler);
        } else {
            return Original<Target>::thunk(std::forward<Handler>(handler));
        }
    }

    // Puts a handler in front of a function: every call of it reaches the handler, as (next) or (next, arguments...).
    template<auto Target, typename Handler>
        requires reflect::SpecializationOf<decltype(Target), ^^Symbol>
    void detour(Handler&& handler) {
        claim(Target.address);

        hooked<Target> = checked(
            SafetyHookInline::create(Target.get(), destination<Target>(std::forward<Handler>(handler)))
        );
    }

    // Puts a handler in front of a function for one call site only.
    template<auto Target, typename Handler>
        requires reflect::SpecializationOf<decltype(Target), ^^Call>
    void detour(Handler&& handler) {
        constexpr std::array<std::uint8_t, 6> jump_through_next_qword{0xFF, 0x25};
        constexpr std::uint8_t call{0xE8};
        const auto& [site, callee] = Target;

        claim(site);

        if (*site.template as<const std::uint8_t*>() != call
            or site + relative_branch_length + *(site + 1uz).template as<const std::int32_t*>() != callee.address) {
            panic("{} is not a call to {}", site, callee.address);
        }

        const auto code = bytes_of(
            jump_through_next_qword,
            reinterpret_cast<std::uintptr_t>(destination<Target>(std::forward<Handler>(handler)))
        );
        const Address entry{allocate_near<std::byte>(site, code.size()).data()};

        write(entry, code);
        write(site + 1uz, bytes_of(static_cast<std::int32_t>(entry - (site + relative_branch_length))));
    }

    template<auto Target, std::size_t Index>
    auto& bound(safetyhook::Context& context) {
        using T = std::remove_cvref_t<decltype(Target)>::template Type<Index>;
        const auto& [base, offset, indirect] = Target.operands[Index];
        auto& slot = context.*base;

        return indirect ? *(Address{slot} + offset).template as<T*>() : *std::start_lifetime_as<T>(&slot);
    }

    // Runs a handler each time execution reaches an instruction, with references to the instruction's operands.
    template<auto Target, typename Handler>
        requires reflect::SpecializationOf<decltype(Target), ^^Mid>
    void detour(Handler&& handler) {
        claim(Target.address);

        static std::decay_t<Handler> stored{std::forward<Handler>(handler)};

        static const auto hook = checked(SafetyHookMid::create(
            Target.address.template as<void*>(),
            +[](safetyhook::Context& context) {
                static constexpr auto [...index] = std::make_index_sequence<Target.operands.size()>{};

                stored(bound<Target, index>(context)...);
            }
        ));
    }

    // A static function as a handler; a function template is one that takes whatever next it is given.
    template<std::meta::info Function>
    inline constexpr auto handler_of = [] {
        if constexpr (std::meta::is_function_template(Function)) {
            return [](auto&&... arguments) -> decltype(auto)
                requires requires { template [: Function :](std::forward<decltype(arguments)>(arguments)...); } {
                return template [: Function :](std::forward<decltype(arguments)>(arguments)...);
            };
        } else {
            return &[: Function :];
        }
    }();

    // Detours the symbol of the namespace Symbols that Function is named after. A symbol that is an array of call
    // sites gets the handler at each of them.
    template<std::meta::info Symbols, std::meta::info Function>
    void detour_named() {
        constexpr auto symbol = reflect::member_named(Symbols, std::meta::identifier_of(Function));
        static_assert(symbol.has_value(), "a handler is named after the symbol it hooks");
        constexpr auto target = [: *symbol :];

        if constexpr (reflect::SpecializationOf<decltype(target), ^^std::array>) {
            template for (constexpr auto site : [: *symbol :]) {
                detour<site>(handler_of<Function>);
            }
        } else {
            detour<target>(handler_of<Function>);
        }
    }

    // The hooks of a struct: each of its static functions is the handler of the symbol in Symbols it is named after.
    // It is a component facet (component/component.hpp) as it stands.
    template<std::meta::info Symbols>
    struct Detours {
        template<typename Handlers>
        static void install() {
            template for (constexpr auto function : reflect::functions<Handlers>) {
                detour_named<Symbols, function>();
            }
        }
    };
}
