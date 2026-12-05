namespace crystal::scheduler {
    void Queue::once(Task task, const Duration delay, const Scope& scope) {
        posted_.post({std::move(task), delay, std::nullopt, &scope, scope.generation});
    }

    void Queue::loop(Task task, const Duration period, const Scope& scope) {
        posted_.post({std::move(task), Duration::zero(), period, &scope, scope.generation});
    }

    void Queue::run(const Duration elapsed) {
        std::ignore = advance(posted_.collect(), elapsed);
    }

    void Queue::serve() {
        Stopwatch watch{};
        std::optional<Duration> next{};

        while (true) {
            next = advance(posted_.await(next), watch.lap());
        }
    }

    std::optional<Duration> Queue::advance(std::vector<Job> arrived, const Duration elapsed) {
        std::erase_if(jobs_, std::not_fn(&Job::wait));

        for (auto& job : jobs_) {
            *job.wait -= elapsed;
        }

        jobs_.append_range(arrived | std::views::as_rvalue);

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
