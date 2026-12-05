#pragma once

namespace crystal::gui::menu {
    // A value a control shows and changes, wherever it is kept.
    template<typename T>
    struct Bound {
        std::function<T()> get;
        std::function<void(T)> set;
    };

    template<typename T>
    [[nodiscard]] Bound<T> bound(T& variable) {
        return {
            .get = [&variable] {
                return variable;
            },
            .set = [&variable](const T& value) {
                variable = value;
            },
        };
    }

    template<typename To, typename From, typename View, typename Update>
    [[nodiscard]] Bound<To> adapted(const Bound<From> source, View view, Update update) {
        return {
            .get = [source, view = std::move(view)] {
                return std::invoke(view, source.get());
            },
            .set = [source, update = std::move(update)](const To& value) {
                source.set(std::invoke(update, source.get(), value));
            },
        };
    }
}
