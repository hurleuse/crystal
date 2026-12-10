#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

#include "core/bytes.hpp"
#include "memory/address.hpp"
#include "memory/patch.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        struct Patches : testing::Suite<Patches> {
            static void a_patch_puts_back_the_bytes_it_replaced() {
                std::array<std::uint8_t, 4> bytes{1, 2, 3, 4};

                {
                    const memory::Patch patch{bytes.data(), bytes_of(std::uint8_t{9}, std::uint8_t{8})};

                    testing::expect_equal(bytes, std::array<std::uint8_t, 4>{9, 8, 3, 4});
                }

                testing::expect_equal(bytes, std::array<std::uint8_t, 4>{1, 2, 3, 4});
            }

            static void skipping_code_writes_a_jump_to_its_end() {
                std::array<std::uint8_t, 16> code{};

                memory::skip({code.data(), code.data() + code.size()});

                testing::expect_equal(code.front(), 0xE9);
                testing::expect_equal(memory::read<std::int32_t>(code.data() + 1), 11);
            }

            static void memory_allocated_near_an_address_is_within_reach_of_a_branch() {
                static int anchor{};
                const auto block = memory::allocate_near<std::byte>(&anchor, 64uz);
                const auto distance = memory::Address{block.data()} - memory::Address{&anchor};

                testing::expect_equal(block.size(), 64uz);
                testing::expect(std::abs(distance) < std::numeric_limits<std::int32_t>::max(), "a rel32 away");
            }
        };
    }
}
