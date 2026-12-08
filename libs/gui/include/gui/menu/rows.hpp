#pragma once

#include "gui/input.hpp"
#include "gui/menu/bound.hpp"

// What a page of a menu is made of: rows, each a label and a control.
namespace crystal::gui::menu {
    struct Range {
        float min;
        float max;
        float step;
    };

    [[nodiscard]] constexpr double slider_step(const double wanted) {
        for (auto decade = 0.01;; decade *= 10.0) {
            for (const auto multiple : {1.0, 2.0, 5.0}) {
                if (multiple * decade >= wanted) {
                    return multiple * decade;
                }
            }
        }
    }

    // A range for a value that has none of its own: wide enough for a few times what it was and for what it is now.
    [[nodiscard]] constexpr Range range_around(const double original, const double current, const bool whole) {
        constexpr auto slider_stops = 200.0;
        const auto reach = std::max({std::abs(original) * 4.0, std::abs(current), whole ? 100.0 : 1.0});
        const auto step = slider_step(std::max(reach / slider_stops, whole ? 1.0 : 0.0));
        const auto top = std::ceil(reach / step) * step;
        const auto bottom = std::min(original, current) < 0.0 ? -top : 0.0;

        return {
            .min = static_cast<float>(bottom),
            .max = static_cast<float>(top),
            .step = static_cast<float>(step),
        };
    }

    inline constexpr std::string_view none_label{"None"};

    struct Action {
        std::function<void()> run;
    };

    struct Readout {
        std::function<std::string()> shown;
        Action action = {.run = [] {}};
    };

    struct Toggle {
        Bound<bool> state;
    };

    struct Slider {
        Bound<float> value;
        Range range;
    };

    struct Choice {
        Bound<std::size_t> index;
        std::vector<std::string> options;
        Action action = {};
    };

    struct Keys {
        Bound<input::Binding> binding;
    };

    struct Text {
        Bound<std::string> value;
        std::size_t limit;
    };

    struct Row;

    struct Page {
        std::string title;
        std::vector<Row> rows;
        bool edits_change_rows = true;
    };

    // A page is asked for again whenever it is shown or one of its rows was used, so it shows things as they are.
    using Source = std::function<Page()>;

    struct Submenu {
        Source open;
    };

    using Control = std::variant<Action, Readout, Submenu, Toggle, Slider, Choice, Keys, Text>;

    struct Row {
        std::string label;
        Control control;

        Row(std::string text, Control held);
        Row(const Row&);
        Row(Row&&) noexcept;
        Row& operator=(const Row&);
        Row& operator=(Row&&) noexcept;
        ~Row();
    };

    template<std::predicate Check>
    [[nodiscard]] Source available(Check check, std::string missing, Source source) {
        return [check = std::move(check), missing = std::move(missing), source = std::move(source)] {
            return check()
                ? source()
                : Page{
                    .title = missing,
                    .rows = {},
                };
        };
    }

    [[nodiscard]] Row submenu(std::string title, std::function<std::vector<Row>()> rows);

    template<typename Find, typename Build>
    [[nodiscard]] Row submenu(std::string title, Find find, Build build, std::string missing) {
        if constexpr (std::invocable<const Build&>) {
            return {
                title,
                Submenu{
                    .open = [
                        title = std::move(title),
                        find = std::move(find),
                        build = std::move(build),
                        missing = std::move(missing)
                    ] -> Page {
                        if (not find()) {
                            return {
                                .title = missing,
                                .rows = {},
                            };
                        }

                        return {
                            .title = title,
                            .rows = build(),
                        };
                    }
                },
            };
        } else {
            return {
                std::move(title),
                Submenu{
                    .open = [
                        find = std::move(find),
                        build = std::move(build),
                        missing = std::move(missing)
                    ] -> Page {
                        const auto found = find();

                        if (not found) {
                            return {
                                .title = missing,
                                .rows = {},
                            };
                        }

                        return build(*found);
                    }
                },
            };
        }
    }

    template<typename T>
    struct Option {
        T value;
        std::string label;
    };

    template<typename T, std::ranges::forward_range Options>
        requires std::same_as<std::ranges::range_value_t<Options>, Option<T>>
    [[nodiscard]] Choice choice(Bound<T> value, Options&& options, Action action = {}) {
        auto items = options
            | std::views::transform([](auto&& option) -> decltype(auto) {
                return std::forward_like<Options>(option.value);
            })
            | std::ranges::to<std::vector<T>>();

        return {
            .index = {
                .get = [get = std::move(value.get), items] {
                    return (items | index_of(get())).value();
                },
                .set = [set = std::move(value.set), items = std::move(items)](const std::size_t index) {
                    set(items[index]);
                },
            },
            .options = options
                | std::views::transform([](auto&& option) -> decltype(auto) {
                    return std::forward_like<Options>(option.label);
                })
                | std::ranges::to<std::vector<std::string>>(),
            .action = std::move(action),
        };
    }

    template<typename T>
    using Unwrapped = std::remove_cvref_t<decltype(*std::optional{std::declval<T>()})>;

    // The enumerators of an enumeration by name, with None first for an optional one.
    template<typename T>
        requires reflect::Enumeration<Unwrapped<T>>
    [[nodiscard]] Choice choice(Bound<T> value, Action action = {}) {
        std::vector<Option<T>> options{};

        if constexpr (not reflect::Enumeration<T>) {
            options.push_back({
                .value = std::nullopt,
                .label = std::string{none_label},
            });
        }

        for (const auto& [enumerator, name] : reflect::named_enumerators<Unwrapped<T>>) {
            options.push_back({
                .value = enumerator,
                .label = titled(name),
            });
        }

        return choice(std::move(value), std::move(options), std::move(action));
    }

    [[nodiscard]] Row marked(std::string label, std::function<bool()> chosen, std::function<void()> pick);

    template<typename T>
    [[nodiscard]] Row marked(std::string label, const Bound<T>& current, T value) {
        auto chosen = [get = current.get, value] {
            return get() == value;
        };

        return marked(
            std::move(label),
            std::move(chosen),
            [set = current.set, value = std::move(value)] {
                set(value);
            }
        );
    }

    template<typename T, std::ranges::input_range Options>
        requires std::same_as<std::ranges::range_value_t<Options>, Option<T>>
    [[nodiscard]] std::vector<Row> marked(const Bound<T>& current, Options&& options) {
        return options
            | std::views::transform([&current](auto&& option) {
                return marked(
                    std::forward_like<Options>(std::forward<decltype(option)>(option).label),
                    current,
                    std::forward_like<Options>(std::forward<decltype(option)>(option).value)
                );
            })
            | std::ranges::to<std::vector>();
    }

    // A row for each name, with the names that start with the same words gathered into submenus.
    [[nodiscard]] std::vector<Row> prefix_tree(
        std::span<const std::string> names,
        const std::function<void(const std::string&)>& pick,
        std::size_t words = 1uz
    );
}
