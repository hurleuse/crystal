#pragma once

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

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

        void collect(std::vector<T>& out) {
            out.clear();

            const std::scoped_lock _{mutex_};
            items_.swap(out);
        }

        [[nodiscard]] std::vector<T> collect() {
            std::vector<T> out{};
            collect(out);

            return out;
        }

        void clear() {
            const std::scoped_lock _{mutex_};
            items_.clear();
        }

        void await(const std::optional<std::chrono::nanoseconds> patience, std::vector<T>& out) {
            out.clear();

            std::unique_lock lock{mutex_};

            const auto arrived = [this] {
                return not items_.empty();
            };

            if (patience) {
                arrival_.wait_for(lock, *patience, arrived);
            } else {
                arrival_.wait(lock, arrived);
            }

            items_.swap(out);
        }

        [[nodiscard]] std::vector<T> await(const std::optional<std::chrono::nanoseconds> patience) {
            std::vector<T> out{};
            await(patience, out);

            return out;
        }

    private:
        std::mutex mutex_;
        std::condition_variable arrival_;
        std::vector<T> items_;
    };
}
