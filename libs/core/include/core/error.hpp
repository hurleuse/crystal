#pragma once

#include <array>
#include <bit>
#include <concepts>
#include <cstdint>
#include <format>
#include <functional>
#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <windows.h>

#include "core/text.hpp"

namespace crystal {
    [[noreturn]] void panic_formatted(std::string_view pattern, std::format_args args);

    template<typename... Args>
    [[noreturn]] void panic(const std::format_string<Args...> pattern, Args&&... args) {
        panic_formatted(pattern.get(), std::make_format_args(args...));
    }

    [[nodiscard]] std::string system_message(DWORD code);

    template<typename T>
    [[nodiscard]] std::string described(const T& value) {
        if constexpr (std::is_pointer_v<T>) {
            if (value == nullptr) {
                return "0x0";
            }
        }

        if constexpr (std::convertible_to<const T&, std::wstring_view>) {
            return formatted("'{}'", narrow(value));
        } else if constexpr (std::convertible_to<const T&, std::string_view>) {
            return formatted("'{}'", std::string_view{value});
        } else if constexpr (std::is_pointer_v<T>) {
            return formatted("{:#x}", std::bit_cast<std::uintptr_t>(value));
        } else if constexpr (std::formattable<T, char>) {
            return formatted("{}", value);
        } else {
            return std::string{std::meta::display_string_of(^^T)};
        }
    }

    struct LastError {
        [[nodiscard]] static std::optional<std::string> error(const auto& result) {
            return not result ? std::optional{system_message(::GetLastError())} : std::nullopt;
        }
    };

    struct HResult {
        [[nodiscard]] static std::optional<std::string> error(const HRESULT result) {
            return result < 0 ? std::optional{system_message(static_cast<DWORD>(result))} : std::nullopt;
        }
    };

    struct NonNull {
        [[nodiscard]] static std::optional<std::string> error(const auto* const result) {
            return result == nullptr ? std::optional<std::string>{"null pointer"} : std::nullopt;
        }
    };

    struct Engaged {
        [[nodiscard]] static std::optional<std::string> error(const auto& result) {
            if (result) {
                return std::nullopt;
            }

            if constexpr (requires { result.error().type; }) {
                return formatted("{}", result.error().type);
            } else if constexpr (requires { result.error(); }) {
                return formatted("{}", result.error());
            } else {
                return "no value";
            }
        }

        static constexpr auto unwrap(auto&& result) {
            return *std::forward<decltype(result)>(result);
        }
    };

    template<typename C = Engaged, typename T, typename... Args>
        requires (sizeof...(Args) == 0uz or std::invocable<T, Args...>)
    auto checked(T&& target, Args&&... arguments) {
        auto&& result = [&] -> decltype(auto) {
            if constexpr (std::invocable<T, Args...>) {
                return std::invoke(std::forward<T>(target), std::forward<Args>(arguments)...);
            } else {
                return std::forward<T>(target);
            }
        }();

        if (const auto reason = C::error(result)) {
            const std::array<std::string, sizeof...(Args)> inputs{described(arguments)...};

            panic("{} check failed for ({}): {}", std::meta::identifier_of(^^C), inputs | joined(", "), *reason);
        }

        if constexpr (requires { C::unwrap(std::forward<decltype(result)>(result)); }) {
            return C::unwrap(std::forward<decltype(result)>(result));
        } else {
            return std::forward<decltype(result)>(result);
        }
    }
}
