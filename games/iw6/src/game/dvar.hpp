#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <meta>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "component/component.hpp"
#include "core/error.hpp"
#include "core/ranges.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "game/game.hpp"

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
        std::string help;
    };

    using Patch = std::move_only_function<void(Type, Flags&, game::DvarValue&, game::DvarLimits&) const>;

    inline std::vector<std::pair<std::string_view, Patch>> overrides{};
    // Dvar_Register* callers pass static string literals (the engine itself does not copy descriptions).
    inline std::array<std::atomic<const char*>, game::dvar_pool_size> descriptions{};

    [[nodiscard]] inline std::optional<std::size_t> pool_index(const game::Dvar& dvar) {
        const auto address = reinterpret_cast<std::uintptr_t>(&dvar);
        const auto base = reinterpret_cast<std::uintptr_t>(game::dvar_pool.get());
        const auto span = game::dvar_pool_size * sizeof(game::Dvar);

        if (address < base or address - base >= span or (address - base) % sizeof(game::Dvar) != 0uz) {
            return std::nullopt;
        }

        return (address - base) / sizeof(game::Dvar);
    }

    inline void record_description(const game::Dvar& dvar, const char* const text) {
        if (const auto slot = pool_index(dvar)) {
            descriptions[*slot].store(text, std::memory_order_release);
        }
    }

    [[nodiscard]] inline std::string_view help(const game::Dvar& dvar) {
        if (const auto slot = pool_index(dvar)) {
            if (const auto* const text = descriptions[*slot].load(std::memory_order_acquire)) {
                return text;
            }
        }

        return {};
    }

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

    [[nodiscard]] inline std::string vector_domain_text(const int components, const game::DvarRange<float>& range) {
        const auto& [min, max] = range;
        const auto min_open = min <= std::numeric_limits<float>::lowest();
        const auto max_open = max >= std::numeric_limits<float>::max();

        if (min_open and max_open) {
            return formatted("Domain is any {}D vector", components);
        }

        if (min_open) {
            return formatted("Domain is any {}D vector with components {:g} or smaller", components, max);
        }

        if (max_open) {
            return formatted("Domain is any {}D vector with components {:g} or bigger", components, min);
        }

        return formatted("Domain is any {}D vector with components from {:g} to {:g}", components, min, max);
    }

    [[nodiscard]] inline std::string domain_text(const game::Dvar& dvar) {
        using enum Type;
        const auto& domain = dvar.domain;

        switch (dvar.type) {
            case boolean:
                return "Domain is 0 or 1";
            case floating: {
                const auto& [min, max] = domain.floating;
                const auto min_open = min <= std::numeric_limits<float>::lowest();
                const auto max_open = max >= std::numeric_limits<float>::max();

                if (min_open and max_open) {
                    return "Domain is any number";
                }

                if (min_open) {
                    return formatted("Domain is any number {:g} or smaller", max);
                }

                if (max_open) {
                    return formatted("Domain is any number {:g} or bigger", min);
                }

                return formatted("Domain is any number from {:g} to {:g}", min, max);
            }
            case vec2:
                return vector_domain_text(2, domain.vec2);
            case vec3:
            case vec3_color:
                return vector_domain_text(3, domain.vec3);
            case vec4:
                return vector_domain_text(4, domain.vec4);
            case integer: {
                const auto& [min, max] = domain.integer;
                const auto min_open = min == std::numeric_limits<std::int32_t>::min();
                const auto max_open = max == std::numeric_limits<std::int32_t>::max();

                if (min_open and max_open) {
                    return "Domain is any integer";
                }

                if (min_open) {
                    return formatted("Domain is any integer {} or smaller", max);
                }

                if (max_open) {
                    return formatted("Domain is any integer {} or bigger", min);
                }

                return formatted("Domain is any integer from {} to {}", min, max);
            }
            case enumeration: {
                std::string text{"Domain is one of the following:"};

                if (domain.enumeration.strings != nullptr and domain.enumeration.count > 0) {
                    const std::span strings{
                        domain.enumeration.strings,
                        static_cast<std::size_t>(domain.enumeration.count),
                    };

                    for (const auto [index, name] : std::views::enumerate(strings)) {
                        if (name != nullptr) {
                            text.append(formatted("\n  {:2}: {}", index, name));
                        }
                    }
                }

                return text;
            }
            case string:
                return "Domain is any text";
            case color:
                return "Domain is any 4-component color, in RGBA format";
        }

        panic("dvar '{}' has unknown type {}", dvar.name, std::to_underlying(dvar.type));
    }

    [[nodiscard]] inline Description description(const game::Dvar& dvar) {
        return {
            .value = game::dvar_displayable_value(&dvar),
            .reset = game::dvar_value_to_string(&dvar, dvar.reset),
            .domain = domain_text(dvar),
            .help = std::string{help(dvar)},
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

            Definition<kind> definition{
                .flags = flags,
                .value = value.[: value_of<kind> :],
                .limits = limits.[: limits_of<kind> :],
            };
            Edit(definition);
        });
    }
}

namespace crystal::facets {
    struct Dvars : component::RegisteredBy<^^dvar::override> {};
}
