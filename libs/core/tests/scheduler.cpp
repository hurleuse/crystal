#include <chrono>
#include <future>
#include <thread>

#include "core/scheduler.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        using namespace std::chrono_literals;

        struct Scheduler : testing::Suite<Scheduler> {
            static void a_task_runs_once_when_its_delay_has_passed() {
                scheduler::Queue queue{};
                int runs{};

                queue.once(
                    [&] {
                        ++runs;
                    },
                    10ms
                );

                queue.run(0ms);
                queue.run(9ms);
                testing::expect_equal(runs, 0);

                queue.run(1ms);
                testing::expect_equal(runs, 1);

                queue.run(50ms);
                testing::expect_equal(runs, 1);
            }

            static void a_loop_that_falls_behind_runs_once_per_pass() {
                scheduler::Queue queue{};
                scheduler::Scope scope{};
                int runs{};

                queue.loop(
                    [&] {
                        ++runs;
                    },
                    10ms,
                    scope
                );

                queue.run(0ms);
                testing::expect_equal(runs, 1);

                queue.run(10ms);
                testing::expect_equal(runs, 2);

                queue.run(35ms);
                testing::expect_equal(runs, 3);

                scope.cancel();
                queue.run(10ms);
                testing::expect_equal(runs, 3);
            }

            static void a_task_posted_by_a_task_waits_for_the_next_pass() {
                scheduler::Queue queue{};
                int runs{};

                queue.once([&] {
                    queue.once([&] {
                        ++runs;
                    });
                });

                queue.run(0ms);
                testing::expect_equal(runs, 0);

                queue.run(0ms);
                testing::expect_equal(runs, 1);
            }

            static void a_served_queue_runs_what_other_threads_post() {
                static scheduler::Queue queue{};
                std::promise<std::thread::id> ran{};

                std::thread{[] {
                    queue.serve();
                }}.detach();

                queue.once(
                    [&] {
                        ran.set_value(std::this_thread::get_id());
                    },
                    5ms
                );

                testing::expect(ran.get_future().get() != std::this_thread::get_id(), "the serving thread");
            }
        };
    }
}
