#pragma once

namespace crystal {
    // Gives a variable another value until the end of the scope.
    template<typename T>
    class ScopedValue {
    public:
        ScopedValue(T& target, T temporary)
            : target_{target}, previous_{std::exchange(target, std::move(temporary))} {}

        ~ScopedValue() {
            target_ = std::move(previous_);
        }

    private:
        T& target_;
        T previous_;
    };
}
