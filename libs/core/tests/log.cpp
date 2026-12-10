#include "core/log.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        struct Log : testing::Suite<Log> {
            static void a_message_of_two_lines_is_kept_as_two() {
                log::warn("first\nsecond {}", 2);

                log::read([](const log::Lines& lines) {
                    testing::expect(lines.size() >= 2uz, "two lines");
                    testing::expect_equal(lines[lines.size() - 2uz].text, "first");
                    testing::expect_equal(lines.back().text, "second 2");
                    testing::expect_equal(lines.back().level, log::Level::warn);
                });
            }

            static void clear_empties_the_backlog() {
                log::info("kept until cleared");
                log::clear();

                log::read([](const log::Lines& lines) {
                    testing::expect(lines.empty(), "empty backlog");
                });
            }
        };
    }
}
