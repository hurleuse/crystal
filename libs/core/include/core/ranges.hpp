#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <optional>
#include <ranges>
#include <span>
#include <type_traits>
#include <utility>

namespace crystal {
    [[nodiscard]] constexpr bool one_of(const auto& value, const auto&... candidates) {
        return ((value == candidates) or ...);
    }

    [[nodiscard]] constexpr bool between(const auto& value, const auto& low, const auto& high) {
        return low <= value and value <= high;
    }

    [[nodiscard]] constexpr auto lookup(auto& map, const auto& key) {
        const auto found = map.find(key);

        return found != map.end() ? std::optional<decltype((found->second))>{found->second} : std::nullopt;
    }

    constexpr void assign_or_erase(auto& map, const auto& key, const auto& value, const auto& original) {
        if (value == original) {
            map.erase(key);
        } else {
            map.insert_or_assign(key, value);
        }
    }

    template<std::ranges::range R>
    using Found = std::conditional_t<
        std::ranges::borrowed_range<R> and std::is_lvalue_reference_v<std::ranges::range_reference_t<R>>,
        std::ranges::range_reference_t<R>,
        std::ranges::range_value_t<R>
    >;

    template<typename F>
    struct RangeClosure : F, std::ranges::range_adaptor_closure<RangeClosure<F>> {
        constexpr explicit RangeClosure(F operation) : F{std::move(operation)} {}

        using F::operator();
    };

    template<const auto& Search>
    inline constexpr auto finder = []<typename... Args>(Args&&... arguments) {
        return RangeClosure{
            [...arguments = std::forward<Args>(arguments)]<std::ranges::input_range R>(
                R&& range
            ) -> std::optional<Found<R>> {
                const auto found = Search(range, arguments...);

                if (found == std::ranges::end(range)) {
                    return std::nullopt;
                }

                if constexpr (std::ranges::borrowed_range<R> or std::ranges::view<std::remove_cvref_t<R>>) {
                    return std::optional<Found<R>>{*found};
                } else {
                    return std::optional<Found<R>>{std::ranges::iter_move(found)};
                }
            }
        };
    };

    inline constexpr auto index_of = []<typename... Args>(Args&&... arguments) {
        return RangeClosure{
            [...arguments = std::forward<Args>(arguments)]<std::ranges::forward_range R>(
                R&& range
            ) -> std::optional<std::size_t> {
                const auto found = std::ranges::find(range, arguments...);
                if (found == std::ranges::end(range)) {
                    return std::nullopt;
                }

                return static_cast<std::size_t>(std::ranges::distance(std::ranges::begin(range), found));
            }
        };
    };

    inline constexpr auto find = finder<std::ranges::find>;
    inline constexpr auto find_if = finder<std::ranges::find_if>;

    template<typename T>
    [[nodiscard]] constexpr std::optional<std::span<T>> take_prefix(
        std::span<T>& source,
        const std::size_t count
    ) noexcept {
        if (count > source.size()) {
            return std::nullopt;
        }

        const auto prefix = source.first(count);
        source = source.subspan(count);

        return prefix;
    }

    inline constexpr auto non_null = std::views::filter([](const auto* const pointer) {
        return pointer != nullptr;
    });

    template<typename T, typename Projection = std::identity>
    [[nodiscard]] constexpr std::ranges::view auto until_zero(T* const first, Projection projection = {}) {
        using Key = std::remove_cvref_t<std::invoke_result_t<const Projection&, T&>>;

        return std::views::iota(first)
            | std::views::take_while([projection = std::move(projection)](T* const item) {
                return std::invoke(projection, *item) != Key{};
            })
            | std::views::transform([](T* const item) -> T& {
                return *item;
            });
    }
}
