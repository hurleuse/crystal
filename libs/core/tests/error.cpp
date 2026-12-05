#include <expected>

namespace crystal {
    namespace {
        struct Errors : testing::Suite<Errors> {
            static void a_check_that_holds_gives_what_it_checked() {
                const int value{7};

                testing::expect_equal(*checked<NonNull>(&value), 7);
                testing::expect_equal(checked(std::expected<int, std::string>{3}), 3);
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
