#include <array>
#include <cstdint>
#include <cstring>
#include <safetyhook.hpp>
#include <windows.h>

#include "core/bytes.hpp"
#include "core/error.hpp"
#include "memory/address.hpp"
#include "memory/hook.hpp"
#include "memory/patch.hpp"
#include "testing/testing.hpp"

// Machine code at addresses the tests choose, the way a game's functions are at addresses a mod knows.
namespace crystal::tested {
    inline constexpr memory::Address page{0x2'0000'0000};

    inline constexpr memory::Symbol<int(int)> doubled{page};
    inline constexpr memory::Symbol<int(int)> tripled{page + 0x40};
    inline constexpr memory::Symbol<int(int)> first_caller{page + 0x80};
    inline constexpr memory::Symbol<int(int)> second_caller{page + 0xC0};

    inline constexpr memory::Mid<int> doubled_argument{page, {memory::Operand{&safetyhook::Context::rcx}}};
    inline constexpr memory::Call<int(int)> first_call{first_caller.address + 4, doubled};
    inline constexpr memory::Call<int(int)> miscalled{first_caller.address + 4, tripled};

    inline constexpr std::array<memory::Call<int(int)>, 2> calls_of_doubled{{
        {first_caller.address + 4, doubled},
        {second_caller.address + 4, doubled},
    }};
}

namespace crystal {
    namespace {
        void load() {
            constexpr auto size = 0x1000uz;
            constexpr DWORD access{PAGE_EXECUTE_READWRITE};
            constexpr auto mov_eax_ecx_add_eax_ecx_nop_ret = std::to_array<std::uint8_t>({0x89, 0xC8, 0x01, 0xC8, 0x90, 0xC3});
            constexpr auto lea_eax_rcx_rcx_2_nop_nop_ret = std::to_array<std::uint8_t>({0x8D, 0x04, 0x49, 0x90, 0x90, 0xC3});
            constexpr auto sub_rsp_28 = std::to_array<std::uint8_t>({0x48, 0x83, 0xEC, 0x28});
            constexpr auto add_rsp_28_ret = std::to_array<std::uint8_t>({0x48, 0x83, 0xC4, 0x28, 0xC3});
            constexpr std::uint8_t call{0xE8};

            auto* const code = checked<LastError>(::VirtualAlloc, tested::page.as<void*>(), size, DWORD{MEM_RESERVE | MEM_COMMIT}, access);

            std::memset(code, 0xCC, size);
            memory::write(tested::doubled.address, bytes_of(mov_eax_ecx_add_eax_ecx_nop_ret));
            memory::write(tested::tripled.address, bytes_of(lea_eax_rcx_rcx_2_nop_nop_ret));

            for (const auto& [site, callee] : tested::calls_of_doubled) {
                const auto distance = static_cast<std::int32_t>(callee.address - (site + memory::relative_branch_length));

                memory::write(site + -4, bytes_of(sub_rsp_28, call, distance, add_rsp_28_ret));
            }
        }

        struct NamedHandlers {
            static int doubled(const auto next, const int value) {
                return next() + value;
            }

            static int tripled(const int value) {
                return memory::original<tested::tripled>(value) + 1;
            }
        };

        struct CallSiteHandlers {
            static int calls_of_doubled(const auto next) {
                return next() + 100;
            }
        };

        struct Hooks : testing::Suite<Hooks> {
            static void the_code_under_test_does_what_its_names_say() {
                load();

                testing::expect_equal(tested::doubled(5), 10);
                testing::expect_equal(tested::tripled(5), 15);
                testing::expect_equal(tested::first_caller(5), 10);
                testing::expect_equal(tested::second_caller(6), 12);
            }

            static void a_detoured_function_reaches_its_handler_and_the_original_behind_it() {
                load();

                memory::detour<tested::doubled>([](const auto next, const int value) {
                    return next() + value;
                });

                testing::expect_equal(tested::doubled(5), 15);
                testing::expect_equal(tested::first_caller(5), 15);
                testing::expect_equal(memory::original<tested::doubled>(5), 10);
            }

            [[=testing::Panics{"is hooked twice"}]] static void a_second_handler_on_a_function_panics() {
                load();

                memory::detour<tested::doubled>([](const auto next, const int value) {
                    return next() + value;
                });

                memory::detour<tested::doubled>([](const auto next, const int value) {
                    return next() - value;
                });
            }

            [[=testing::Panics{"is hooked twice"}]] static void a_second_handler_on_a_call_site_panics() {
                load();

                memory::detour<tested::first_call>([](const auto next) {
                    return next() + 1;
                });

                memory::detour<tested::first_call>([](const auto next) {
                    return next() + 2;
                });
            }

            [[=testing::Panics{"is hooked twice"}]] static void a_second_handler_at_an_instruction_panics() {
                load();

                memory::detour<tested::doubled_argument>([](int& value) {
                    value += 1;
                });

                memory::detour<tested::doubled_argument>([](int& value) {
                    value += 2;
                });
            }

            [[=testing::Panics{"is not a call to"}]] static void a_call_site_that_calls_something_else_panics() {
                load();

                memory::detour<tested::miscalled>([](const auto next) {
                    return next();
                });
            }

            static void a_handler_calls_the_original_with_other_arguments() {
                load();

                memory::detour<tested::doubled>([](const auto next, const int value) {
                    return next(value + 1);
                });

                testing::expect_equal(tested::doubled(5), 12);
            }

            static void a_detoured_call_site_leaves_the_other_callers_alone() {
                load();

                memory::detour<tested::first_call>([](const auto next) {
                    return next() + 1;
                });

                testing::expect_equal(tested::first_caller(5), 11);
                testing::expect_equal(tested::second_caller(5), 10);
                testing::expect_equal(tested::doubled(5), 10);
            }

            static void a_handler_at_an_instruction_changes_the_operand_it_is_given() {
                load();

                memory::detour<tested::doubled_argument>([](int& value) {
                    value += 1;
                });

                testing::expect_equal(tested::doubled(5), 12);
            }

            static void handlers_hook_the_symbols_they_are_named_after() {
                load();
                memory::Detours<^^tested>::install<NamedHandlers>();

                testing::expect_equal(tested::doubled(5), 15);
                testing::expect_equal(tested::tripled(5), 16);
            }

            static void a_handler_named_after_an_array_of_call_sites_hooks_each() {
                load();
                memory::Detours<^^tested>::install<CallSiteHandlers>();

                testing::expect_equal(tested::first_caller(5), 110);
                testing::expect_equal(tested::second_caller(5), 110);
                testing::expect_equal(tested::doubled(5), 10);
            }
        };
    }
}
