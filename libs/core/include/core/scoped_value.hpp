#pragma once

#include <utility>

namespace crystal {
    // Gives a variable another value until the end of the scope.
    template<typename T>
    class [[nodiscard]] ScopedValue {
    public:
        constexpr ScopedValue(T& target, T temporary)
            noexcept(noexcept(std::exchange(target, std::move(temporary))))
            : target_{target}, previous_{std::exchange(target, std::move(temporary))} {}

        ScopedValue(const ScopedValue&) = delete;
        ScopedValue& operator=(const ScopedValue&) = delete;

        constexpr ~ScopedValue() {
            target_ = std::move(previous_);
        }

    private:
        T& target_;
        T previous_;
    };
}
