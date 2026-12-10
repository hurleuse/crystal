#include <algorithm>
#include <functional>
#include <numeric>
#include <optional>
#include <ranges>
#include <tuple>
#include <utility>
#include <vector>

#include "core/error.hpp"
#include "core/scheduler.hpp"
#include "core/stopwatch.hpp"

namespace crystal::scheduler {
    void Queue::once(Task task, const Duration delay, const Scope& scope) {
        post(std::move(task), delay, std::nullopt, scope);
    }

    void Queue::loop(Task task, const Duration period, const Scope& scope) {
        post(std::move(task), Duration::zero(), period, scope);
    }

    void Queue::post(Task task, const Duration delay, const std::optional<Duration> period, const Scope& scope) {
        if (not task or delay < Duration::zero() or (period and *period < Duration::zero())) {
            panic("invalid scheduler task, delay or period");
        }

        posted_.post({
            .task = std::move(task),
            .wait = delay,
            .period = period,
            .scope = &scope,
            .generation = scope.generation,
        });
    }

    void Queue::run(const Duration elapsed) {
        if (elapsed < Duration::zero()) {
            panic("scheduler elapsed time must be nonnegative");
        }

        posted_.collect(arrived_);
        std::ignore = advance(elapsed);
    }

    void Queue::serve() {
        Stopwatch watch{};
        std::optional<Duration> next{};

        while (true) {
            posted_.await(next, arrived_);
            next = advance(watch.lap());
            next = next.transform([&](const Duration delay) {
                return std::max(Duration::zero(), delay - watch.elapsed());
            });
        }
    }

    std::optional<Duration> Queue::advance(const Duration elapsed) {
        std::erase_if(jobs_, std::not_fn(&Job::wait));

        for (auto& job : jobs_) {
            job.wait = Duration{std::saturating_sub(job.wait->count(), elapsed.count())};
        }

        jobs_.append_range(arrived_ | std::views::as_rvalue);
        arrived_.clear();

        // A task can leave by a longjmp, as a game engine's error handling does, and never return here. So a job is
        // rescheduled before it runs: one that ran once must not run again on the next pass.
        for (auto& job : jobs_) {
            if (job.scope->generation != job.generation) {
                job.wait.reset();
            } else if (*job.wait <= Duration::zero()) {
                job.wait = job.period.transform([&](const Duration period) {
                    const auto next = *job.wait + period;

                    return next > Duration::zero() ? next : period;
                });

                job.task();
            }
        }

        std::erase_if(jobs_, std::not_fn(&Job::wait));

        return jobs_.empty() ? std::nullopt : std::ranges::min(jobs_ | std::views::transform(&Job::wait));
    }
}
