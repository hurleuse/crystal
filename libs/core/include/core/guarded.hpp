#pragma once

#include <concepts>
#include <functional>
#include <mutex>
#include <utility>

namespace crystal {
    // A value that is only reached with its mutex held.
    template<typename T>
    class Guarded {
    public:
        Guarded() = default;

        template<typename... Args>
            requires std::constructible_from<T, Args...>
        explicit Guarded(std::in_place_t, Args&&... arguments) : value_(std::forward<Args>(arguments)...) {}

        auto with(std::invocable<T&> auto&& use) {
            const std::scoped_lock _{mutex_};

            return std::invoke(std::forward<decltype(use)>(use), value_);
        }

        auto read(std::invocable<const T&> auto&& use) const {
            const std::scoped_lock _{mutex_};

            return std::invoke(std::forward<decltype(use)>(use), value_);
        }

    private:
        mutable std::mutex mutex_;
        T value_{};
    };
}
