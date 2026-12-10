#pragma once

#include <functional>
#include <utility>

namespace crystal::gui::menu {
    // A value a control shows and changes, wherever it is kept.
    template<typename T>
    struct Bound {
        std::function<T()> get;
        std::function<void(T)> set;
        std::function<void(std::function_ref<void(const T&)>)> visit{};

        void read(const std::function_ref<void(const T&)> use) const {
            if (visit) {
                visit(use);
            } else {
                const auto value = get();
                use(value);
            }
        }
    };

    template<typename T>
    [[nodiscard]] Bound<T> bound(T& variable) {
        return {
            .get = [&variable] {
                return variable;
            },
            .set = [&variable](T value) {
                variable = std::move(value);
            },
            .visit = [&variable](const std::function_ref<void(const T&)> use) {
                use(variable);
            },
        };
    }

    template<typename To, typename From, typename View, typename Update>
    [[nodiscard]] Bound<To> adapted(Bound<From> source, View view, Update update) {
        return {
            .get = [get = source.get, view = std::move(view)] {
                return std::invoke(view, get());
            },
            .set = [get = std::move(source.get), set = std::move(source.set), update = std::move(update)](To value) {
                set(std::invoke(update, get(), std::move(value)));
            },
        };
    }
}
