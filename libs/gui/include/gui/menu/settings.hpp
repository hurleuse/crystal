#pragma once

#include <concepts>
#include <functional>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "core/config.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "gui/menu/rows.hpp"

// Rows that edit live settings (core/config.hpp), made from the fields of the settings themselves: a bool is a
// toggle, a number a slider over its Range, an enumeration a choice, a string a text, a binding its keys, and a
// struct a submenu of its own fields.
namespace crystal::gui::menu {
    // The label of a field that is not its name in title case.
    struct Caption {
        const char* text;

        consteval Caption(const std::string_view name) : text{std::define_static_string(name)} {}
    };

    // A field that is kept in the settings and has no row.
    inline constexpr struct Hidden {} hidden{};

    template<std::meta::info Member>
    [[nodiscard]] std::string caption() {
        static constexpr auto custom = reflect::annotation_of<Caption>(Member);

        if constexpr (custom) {
            return custom->text;
        } else {
            return titled(std::meta::identifier_of(Member));
        }
    }

    // A field of live settings: read from the current snapshot and written by an edit.
    template<typename T, typename Root, typename Focus>
    [[nodiscard]] Bound<T> bound(config::Live<Root>& live, const Focus focus) {
        using Field = std::remove_cvref_t<std::invoke_result_t<const Focus&, Root&>>;

        return {
            .get = [&live, focus] {
                return focus(*live.snapshot());
            },
            .set = [&live, focus](Field value) {
                live.edit([&](Root& root) {
                    focus(root) = std::move(value);
                });
            },
            .visit = [&live, focus](const std::function_ref<void(const T&)> use) {
                const auto snapshot = live.snapshot();

                if constexpr (std::same_as<T, Field>) {
                    use(focus(*snapshot));
                } else {
                    const T value = static_cast<T>(focus(*snapshot));
                    use(value);
                }
            },
        };
    }

    template<std::meta::info... Path, typename Root>
    [[nodiscard]] std::vector<Row> rows_at(config::Live<Root>& live);

    template<std::meta::info... Path, typename Root>
    [[nodiscard]] Row row_at(config::Live<Root>& live) {
        static constexpr auto member = Path...[sizeof...(Path) - 1uz];
        using Field = [: std::meta::type_of(member) :];
        auto title = caption<member>();
        constexpr auto focus = [](auto& root) -> auto& {
            return reflect::field_at<Path...>(root);
        };

        if constexpr (std::same_as<Field, bool>) {
            return {std::move(title), Toggle{.state = bound<bool>(live, focus)}};
        } else if constexpr (std::same_as<Field, input::Binding>) {
            return {std::move(title), Keys{.binding = bound<input::Binding>(live, focus)}};
        } else if constexpr (std::same_as<Field, std::string>) {
            return {
                std::move(title),
                Text{
                    .value = bound<std::string>(live, focus),
                    .limit = 32uz,
                },
            };
        } else if constexpr (reflect::Enumeration<Unwrapped<Field>>) {
            return {std::move(title), choice(bound<Field>(live, focus))};
        } else if constexpr (std::is_arithmetic_v<Field>) {
            static constexpr auto range = reflect::annotation_of<Range>(member);
            static_assert(range.has_value(), "a number that is a row of the menu says its Range");

            return {
                std::move(title),
                Slider{
                    .value = bound<float>(live, focus),
                    .range = *range,
                },
            };
        } else {
            return submenu(std::move(title), [&live] {
                return rows_at<Path...>(live);
            });
        }
    }

    template<std::meta::info... Path, typename Root>
    [[nodiscard]] std::vector<Row> rows_at(config::Live<Root>& live) {
        using Group = std::remove_cvref_t<decltype(reflect::field_at<Path...>(*live.snapshot()))>;
        std::vector<Row> rows{};

        template for (constexpr auto member : reflect::fields<Group>) {
            if constexpr (not reflect::annotation_of<Hidden>(member)) {
                rows.push_back(row_at<Path..., member>(live));
            }
        }

        return rows;
    }

    // A row for each field of the part of the settings that has the type Part, the hidden ones aside.
    template<typename Part, typename Root>
        requires reflect::PartOf<Part, Root>
    [[nodiscard]] std::vector<Row> rows(config::Live<Root>& live) {
        return reflect::with_path<Root, Part>([&]<std::meta::info... Path> {
            return rows_at<Path...>(live);
        });
    }

    // The row of one member of a part of the settings.
    template<std::meta::info Member, typename Root>
    [[nodiscard]] Row row(config::Live<Root>& live) {
        return reflect::with_path<Root, typename [: std::meta::parent_of(Member) :]>([&]<std::meta::info... Path> {
            return row_at<Path..., Member>(live);
        });
    }
}
