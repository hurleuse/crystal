#include <array>
#include <cstddef>
#include <cstdint>

#include "memory/address.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        struct Addresses : testing::Suite<Addresses> {
            static void following_pointers_ends_at_the_last_one_or_at_a_null() {
                int target{};
                const auto inner = reinterpret_cast<std::uintptr_t>(&target);
                const std::array outer{std::uintptr_t{}, reinterpret_cast<std::uintptr_t>(&inner)};
                const std::array<std::size_t, 2> through{sizeof(std::uintptr_t), 0uz};
                const std::array<std::size_t, 1> into_null{0uz};

                testing::expect(memory::follow(outer.data(), through) == memory::Address{&target}, "the target");
                testing::expect(not memory::follow(outer.data(), into_null), "nothing behind a null");
            }

            static void a_symbol_calls_the_function_at_its_address() {
                const memory::Symbol<int(int)> negated{+[](const int value) {
                    return -value;
                }};

                testing::expect_equal(negated(4), -4);
            }
        };
    }
}
