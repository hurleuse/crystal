#pragma once

#include <algorithm>
#include <concepts>
#include <cstdint>
#include <format>
#include <functional>
#include <meta>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "component/component.hpp"
#include "core/cstring_view.hpp"
#include "core/error.hpp"
#include "core/log.hpp"
#include "core/reflect.hpp"
#include "core/scheduler.hpp"
#include "core/scope.hpp"
#include "core/text.hpp"
#include "core/vector.hpp"
#include "game/game.hpp"
#include "game/structs/assets.hpp"
#include "game/structs/server.hpp"
#include "tasks.hpp"

namespace crystal::gsc {
    struct Level {};

    struct Function {
        const char* position;
    };

    inline constexpr Level level{};

    using FunctionEntry = std::pair<std::string, std::int32_t>;

    inline scheduler::Scope scripts{};
    inline std::vector<FunctionEntry> functions{};

    inline void register_function(std::string name, const std::int32_t offset) {
        if (const auto existing = std::ranges::find(functions, name, &FunctionEntry::first);
            existing != functions.end()) {
            existing->second = offset;
        } else {
            functions.emplace_back(std::move(name), offset);
        }
    }

    inline void post(scheduler::Task task, const scheduler::Duration delay = {}) {
        tasks::server.once(std::move(task), delay, scripts);
    }

    template<typename... Parts>
    [[noreturn]] void error(const std::format_string<Parts...> format, Parts&&... parts) {
        log::error("script error: {}", formatted(format, std::forward<Parts>(parts)...));
        game::scr_error_internal();
        panic("script error raised outside of a script call");
    }

    template<typename T>
    [[nodiscard]] T take(std::uint32_t& next) {
        if constexpr (reflect::SpecializationOf<T, ^^std::optional>) {
            if (next >= game::scr_get_num_param() or game::scr_get_type(next) == game::ScrVariableType::undefined) {
                ++next;

                return std::nullopt;
            }

            return take<typename T::value_type>(next);
        } else if constexpr (std::is_aggregate_v<T> and not std::same_as<T, Vector> and not std::same_as<T, Function>) {
            T value{};

            template for (constexpr auto member : reflect::fields<T>) {
                value.[: member :] = take<typename [: std::meta::type_of(member) :]>(next);
            }

            return value;
        } else {
            const auto index = next++;

            if constexpr (std::same_as<T, Function>) {
                const auto& [value, type] = *game::scr_get_variable(index);

                if (type != game::ScrVariableType::function) {
                    error("parameter {} is not a function", index);
                }

                return {value.function};
            } else if constexpr (std::same_as<T, Vector>) {
                Vector vector{};
                game::scr_get_vector(index, vector.data());

                return vector;
            } else if constexpr (reflect::Enumeration<T>) {
                const auto* const name = game::scr_get_string(index);

                if (const auto value = reflect::enum_value<T>(name)) {
                    return *value;
                }

                error("parameter {} is \"{}\", not a {}", index, name, std::meta::identifier_of(^^T));
            } else if constexpr (std::integral<T>) {
                return static_cast<T>(game::scr_get_int(index));
            } else if constexpr (std::floating_point<T>) {
                return static_cast<T>(game::scr_get_float(index));
            } else {
                return T{game::scr_get_string(index)};
            }
        }
    }

    template<std::invocable<const game::ScrString*, std::int32_t> F>
    decltype(auto) with_strings(const std::span<const std::string> texts, F&& use) {
        std::vector<game::ScrString> held{};
        std::vector<std::uint32_t> lengths{};
        held.reserve(texts.size());
        lengths.reserve(texts.size());

        const scope_exit release{[&] {
            for (const auto [string, length] : std::views::zip(held, lengths)) {
                game::sl_remove_ref_to_string_of_size(string, length);
            }
        }};

        for (const auto& text : texts) {
            const auto piece = CStringView{text}.first_piece();
            held.push_back(game::sl_get_string(piece.c_str(), 0u));
            lengths.push_back(static_cast<std::uint32_t>(piece.terminated().size()));
        }

        return std::invoke(std::forward<F>(use), std::as_const(held).data(), static_cast<std::int32_t>(held.size()));
    }

    template<typename T>
    void push(const T& value) {
        if constexpr (std::same_as<T, game::Gentity>) {
            game::scr_add_entity(&value);
        } else if constexpr (std::same_as<T, Vector>) {
            game::scr_add_vector(value.data());
        } else if constexpr (std::integral<T>) {
            game::scr_add_int(static_cast<std::int32_t>(value));
        } else if constexpr (reflect::Enumeration<T>) {
            push(reflect::enum_name(value).value());
        } else if constexpr (std::floating_point<T>) {
            game::scr_add_float(static_cast<float>(value));
        } else if constexpr (std::convertible_to<const T&, CStringView>) {
            game::scr_add_string(CStringView{value}.first_piece().c_str());
        } else if constexpr (std::convertible_to<const T&, std::string_view>) {
            game::scr_add_string(std::string{std::string_view{value}}.c_str());
        } else if constexpr (reflect::SpecializationOf<T, ^^std::optional>) {
            if (value) {
                push(*value);
            } else {
                game::scr_add_undefined();
            }
        } else if constexpr (std::ranges::range<T>) {
            game::scr_make_array();

            for (const auto& element : value) {
                push(element);
                game::scr_add_array();
            }
        } else {
            game::scr_make_array();

            reflect::visit_members(value, []<std::meta::info Member>(const auto& field) {
                constexpr auto name = CStringView::static_copy(std::meta::identifier_of(Member));
                push(field);

                const auto key = game::sl_get_string(name.c_str(), 0u);
                game::scr_add_array_string_indexed(key);
                game::sl_remove_ref_to_string_of_size(key, static_cast<std::uint32_t>(name.terminated().size()));
            });
        }
    }

    template<typename Self, typename... Parts>
    void call(Self& self, const std::string_view function, const Parts&... parts) {
        constexpr auto count = static_cast<std::uint32_t>(sizeof...(Parts));
        const auto found = std::ranges::find(functions, function, &FunctionEntry::first);

        if (found == functions.end()) {
            panic("no script function {}", function);
        }

        if constexpr (count > 0u) {
            static constexpr auto [...index] = std::index_sequence_for<Parts...>{};

            (push(parts...[count - 1u - index]), ...);
        }

        if constexpr (std::same_as<std::remove_const_t<Self>, Level>) {
            game::scr_free_thread(game::scr_exec_thread(found->second, count));
        } else {
            game::scr_free_thread(game::scr_exec_ent_thread(&self, found->second, count));
        }
    }

    template<typename Result, typename... Params, typename... Self>
    void dispatch(Result (* const run)(Params...), Self&... self) {
        const auto invoke = [&] -> Result {
            if constexpr (sizeof...(Params) == sizeof...(Self)) {
                return run(self...);
            } else {
                static constexpr auto [...index] = std::make_index_sequence<sizeof...(Params) - sizeof...(Self)>{};
                auto next = 0u;

                return std::apply(run, std::tuple<Params...>{self..., take<Params...[sizeof...(Self) + index]>(next)...});
            }
        };

        if constexpr (std::is_void_v<Result>) {
            invoke();
        } else {
            push(invoke());
        }
    }

    template<typename F>
    concept Method = requires(const F run) {
        []<typename Result, typename Self, typename... Params>(Result (*)(Self&, Params...))
            requires std::same_as<std::remove_const_t<Self>, game::Gentity>
        {}(run);
    };

    struct Builtin {
        std::string_view name;
        std::variant<game::ScrBuiltinFunction, game::ScrBuiltinMethod> handler;
    };

    inline std::vector<Builtin> builtins{};

    template<auto Run>
    void add(const std::string_view name) {
        using Handler = std::conditional_t<Method<decltype(Run)>, game::ScrBuiltinMethod, game::ScrBuiltinFunction>;

        builtins.push_back({
            .name = name,
            .handler = Handler{[](auto... self) -> void {
                dispatch(Run, *game::get_entity(self)...);
            }},
        });
    }
}

namespace crystal::facets {
    struct Builtins : component::RegisteredBy<^^gsc::add> {};
}
