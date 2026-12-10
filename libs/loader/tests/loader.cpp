#include <bit>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

#include "core/module.hpp"
#include "loader/loader.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        // The base CMakeLists.txt links the guests at.
        constexpr std::uintptr_t guest_base{0x3'0000'0000};

        constinit bool loaded{};

        [[nodiscard]] std::filesystem::path hosted(const std::string_view guest) {
            return Module::self().path().parent_path() / guest;
        }

        struct Imports {
            static LANGID GetSystemDefaultLangID() {
                return loaded ? 0x1234 : 0;
            }
        };

        struct Loader : testing::Suite<Loader> {
            static void a_replacement_is_found_by_the_name_of_the_import() {
                loader::Imports imports{};
                imports.replace_all<Imports>();

                const auto replacement = std::bit_cast<std::uintptr_t>(&Imports::GetSystemDefaultLangID);

                testing::expect(imports.replacement("GetSystemDefaultLangID") == replacement, "the replacement");
                testing::expect(not imports.replacement("GetUserDefaultLangID"), "nothing for another import");
            }

            static void a_replacement_owns_its_name() {
                loader::Imports imports{};
                std::string name{"TemporaryName"};
                imports.replace(name, Imports::GetSystemDefaultLangID);
                name.assign(name.size(), 'x');

                testing::expect(imports.replacement("TemporaryName").has_value(), "an owned import name");
            }

            [[=testing::Panics{"GetSystemDefaultLangID is replaced more than once"}]]
            static void a_second_replacement_of_an_import_panics() {
                loader::Imports imports{};
                imports.replace_all<Imports>();
                imports.replace_all<Imports>();
            }

            [[=testing::Panics{"instead of 0x300010000"}]] static void a_program_that_loads_elsewhere_than_expected_panics() {
                loader::run(hosted("loader_guest.exe"), guest_base + 0x10000, {}, [] {});
            }

            [[=testing::Panics{"loader_guest.exe does not import"}]]
            static void a_replacement_for_what_the_program_does_not_import_panics() {
                loader::Imports imports{};
                imports.replace("NoSuchImport", Imports::GetSystemDefaultLangID);

                loader::run(hosted("loader_guest.exe"), guest_base, std::move(imports), [] {});
            }

            [[=testing::Panics{"bytes of TLS do not fit"}]]
            static void a_program_with_more_thread_local_data_than_the_slot_holds_panics() {
                loader::run(hosted("loader_wide_guest.exe"), guest_base, {}, [] {});
            }

            // run never returns: the exit code of the guest is the exit code of the case.
            static void a_program_without_thread_local_data_is_hosted() {
                loader::run(hosted("loader_plain_guest.exe"), guest_base, {}, [] {});
            }

            // run never returns: the guest's exit code is the exit code of this case, and tests/guest/guest.cpp only
            // ends with 0 when it found its thread-local values, the replaced import and its exit handlers.
            static void a_hosted_program_finds_its_thread_locals_replaced_imports_and_exit_handlers() {
                loader::Imports imports{};
                imports.replace_all<Imports>();

                loader::run(hosted("loader_guest.exe"), guest_base, std::move(imports), [] {
                    loaded = true;
                });
            }
        };
    }
}
