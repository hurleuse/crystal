#pragma once

namespace crystal {
    // A value that is only reached with its mutex held.
    template<typename T>
    class Guarded {
    public:
        auto with(std::invocable<T&> auto&& use) {
            const std::scoped_lock _{mutex_};

            return std::invoke(use, value_);
        }

    private:
        std::mutex mutex_;
        T value_{};
    };
}
