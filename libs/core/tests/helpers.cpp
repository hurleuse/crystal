#include <concepts>
#include <map>
#include <mutex>
#include <string>
#include <utility>

#include "core/lockable.hpp"
#include "core/ranges.hpp"
#include "core/reflect.hpp"
#include "core/scope.hpp"
#include "core/scoped_value.hpp"
#include "testing/testing.hpp"

// allow crash-only: observing a scope_fail guard requires catching the test exception.
namespace crystal {
    namespace {
        constinit int depth{};

        static_assert(not std::copy_constructible<ScopedValue<int>> and not std::move_constructible<ScopedValue<int>>);
        static_assert([] {
            int value = 1;
            {
                const ScopedValue outer{value, 2};
                {
                    const ScopedValue inner{value, 3};
                }

                if (value != 2) {
                    return false;
                }
            }

            return value == 1;
        }());

        struct Helpers : testing::Suite<Helpers> {
            [[=testing::Panics{"enum index 1 is outside 1 slots"}]]
            static void an_out_of_bounds_enum_array_key_panics() {
                enum class Key {
                    first,
                };
                const reflect::EnumArray<Key, int> array{};

                testing::expect_equal(array[Key{1}], 0);
            }

            static void a_scope_exit_runs_once_after_transfer_and_can_be_released() {
                int calls{};
                {
                    scope_exit first{[&] noexcept { ++calls; }};
                    const auto last = std::move(first);
                    scope_exit cancelled{[&] noexcept { ++calls; }};
                    cancelled.release();
                }

                testing::expect_equal(calls, 1);
            }

            static void success_and_failure_guards_run_on_their_respective_paths() {
                int successes{};
                int failures{};
                const auto guard = [&](const bool fail) {
                    const scope_success success{[&] noexcept { ++successes; }};
                    const scope_fail failure{[&] noexcept { ++failures; }};
                    if (fail) {
                        throw 1;
                    }
                };

                guard(false);
                try {
                    guard(true);
                } catch (int) {
                    testing::expect_equal(successes, 1);
                    testing::expect_equal(failures, 1);
                }
            }

            static void a_value_equal_to_the_original_is_erased_and_another_is_kept() {
                std::map<std::string, int> edits{{"fov", 90}};

                assign_or_erase(edits, "fov", 65, 65);
                assign_or_erase(edits, "sway", 2, 1);

                testing::expect_equal(edits, std::map<std::string, int>{{"sway", 2}});
            }

            static void a_lock_made_of_two_functions_is_held_for_a_scope() {
                constexpr Lockable lock{
                    [] {
                        ++depth;
                    },
                    [] {
                        --depth;
                    },
                };

                {
                    const std::scoped_lock _{lock};

                    testing::expect_equal(depth, 1);
                }

                testing::expect_equal(depth, 0);
            }

            static void a_scoped_value_is_put_back_at_the_end_of_the_scope() {
                std::string mode{"stock"};

                {
                    const ScopedValue _{mode, std::string{"edited"}};

                    testing::expect_equal(mode, "edited");
                }

                testing::expect_equal(mode, "stock");
            }
        };
    }
}
