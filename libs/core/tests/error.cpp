#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <windows.h>

#include "core/error.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        struct Errors : testing::Suite<Errors> {
            static void a_check_that_holds_gives_what_it_checked() {
                const int value{7};

                testing::expect_equal(*checked<NonNull>(&value), 7);
                testing::expect_equal(checked(std::expected<int, std::string>{3}), 3);
                testing::expect_equal(checked(std::optional{4}), 4);
                checked(std::expected<void, std::string>{});

                const auto consume = [](std::unique_ptr<int> owned) { return std::optional{*owned}; };
                testing::expect_equal(checked(consume, std::make_unique<int>(9)), 9);
            }

            [[=testing::Panics{"no value"}]] static void an_empty_optional_fails_the_engaged_check() {
                checked(std::optional<int>{});
            }

            [[=testing::Panics{"LastError check failed for (0x0)"}]] static void a_failed_check_panics_with_its_arguments() {
                checked<LastError>(::CloseHandle, HANDLE{});
            }

            [[=testing::Panics{"an exception was not caught: bad optional access"}]]
            static void an_exception_nothing_catches_is_a_panic() {
                const std::optional<int> nothing{};

                testing::expect_equal(nothing.value(), 1);
            }
        };
    }
}
