#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

#include "core/mailbox.hpp"

namespace crystal::scheduler {
    using Duration = std::chrono::nanoseconds;
    using Task = std::move_only_function<void()>;

    // What tasks are posted under: cancelling it drops every task posted under it before.
    struct Scope {
        std::atomic<std::uint64_t> generation;

        void cancel() {
            ++generation;
        }
    };

    inline const Scope lasting{};

    // The tasks of one thread. Any thread posts them; the thread that owns the queue runs them, either between its own
    // work (run, with the time that has passed since it last did) or as all it does (serve).
    class Queue {
    public:
        // A queue keeps the address of the scope a task is posted under, so the scope has to outlive the task.
        void once(Task task, Duration delay = {}, const Scope& scope = lasting);
        void loop(Task task, Duration period, const Scope& scope = lasting);
        void once(Task task, Duration delay, const Scope&& scope) = delete;
        void loop(Task task, Duration period, const Scope&& scope) = delete;

        void run(Duration elapsed);
        [[noreturn]] void serve();

    private:
        struct Job {
            Task task;
            std::optional<Duration> wait;
            std::optional<Duration> period;
            const Scope* scope;
            std::uint64_t generation;
        };

        void post(Task task, Duration delay, std::optional<Duration> period, const Scope& scope);
        std::optional<Duration> advance(Duration elapsed);

        Mailbox<Job> posted_;
        std::vector<Job> arrived_;
        std::vector<Job> jobs_;
    };
}
