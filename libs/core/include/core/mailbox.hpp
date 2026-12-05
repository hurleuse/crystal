#pragma once

namespace crystal {
    template<typename T>
    class Mailbox {
    public:
        void post(T item) {
            {
                const std::scoped_lock _{mutex_};
                items_.push_back(std::move(item));
            }

            arrival_.notify_one();
        }

        [[nodiscard]] std::vector<T> collect() {
            const std::scoped_lock _{mutex_};

            return std::exchange(items_, {});
        }

        [[nodiscard]] std::vector<T> await(const std::optional<std::chrono::nanoseconds> patience) {
            std::unique_lock lock{mutex_};

            const auto arrived = [this] {
                return not items_.empty();
            };

            if (patience) {
                arrival_.wait_for(lock, *patience, arrived);
            } else {
                arrival_.wait(lock, arrived);
            }

            return std::exchange(items_, {});
        }

    private:
        std::mutex mutex_;
        std::condition_variable arrival_;
        std::vector<T> items_;
    };
}
