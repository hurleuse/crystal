#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <optional>
#include <print>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#include <windows.h>

#include "core/error.hpp"
#include "core/files.hpp"
#include "core/module.hpp"
#include "core/text.hpp"
#include "testing/testing.hpp"

namespace crystal::testing {
    namespace {
        struct Listed {
            std::string name;
            Case run;
            std::optional<std::string> panic;
        };

        [[nodiscard]] std::vector<Listed> cases() {
            std::vector<Listed> found{};

            for (const auto visit : Module::self().entries<Visit>(".tests")) {
                visit([&](
                    const std::string_view suite,
                    const std::string_view name,
                    const Case run,
                    const std::optional<std::string_view> panic
                ) {
                    found.emplace_back(formatted("{}.{}", suite, name), run, std::optional<std::string>{panic});
                });
            }

            std::ranges::sort(found, {}, &Listed::name);

            return found;
        }

        [[nodiscard]] bool passes_alone(const std::string_view name) {
            const auto command = formatted("\"\"{}\" {} >NUL 2>&1\"", narrow(Module::self().path().native()), name);

            return std::system(command.c_str()) == 0;
        }

        // A case that has to panic runs in a process of its own, which has to die saying so.
        [[nodiscard]] bool panics_alone(const Listed& listed) {
            const auto self = Module::self().path();
            const auto output = std::filesystem::temp_directory_path()
                / formatted("{}.{}.{}.txt", narrow(self.stem().native()), ::GetCurrentProcessId(), listed.name);
            const auto command = formatted(
                "\"\"{}\" --unguarded {} >\"{}\" 2>&1\"",
                narrow(self.native()),
                listed.name,
                narrow(output.native())
            );
            const auto exited = std::system(command.c_str());

            std::ifstream file{output, std::ios::binary};
            const std::string said{std::istreambuf_iterator{file}, {}};

            file.close();
            std::filesystem::remove(output);

            const auto panicked = exited != 0
                and std::ranges::any_of(said | std::views::split('\n'), [&listed](const auto line) {
                    const std::string_view text{line};

                    return text.contains("panic: ") and text.contains(*listed.panic);
                });

            if (not panicked) {
                std::println(
                    stderr,
                    "{} has to panic with \"{}\": it exited with {} and said\n{}",
                    listed.name,
                    *listed.panic,
                    exited,
                    said
                );
            }

            return panicked;
        }

        [[nodiscard]] int run(const std::span<const std::string_view> arguments) {
            const auto all = cases();

            if (arguments.empty()) {
                const auto failed = std::ranges::count_if(all, [](const Listed& listed) {
                    const auto passed = passes_alone(listed.name);
                    std::println("{} {}", passed ? "ok    " : "FAILED", listed.name);

                    return not passed;
                });

                return failed == 0 ? 0 : 1;
            }

            if (arguments.front() == "--list") {
                for (const auto& listed : all) {
                    std::println("{}", listed.name);
                }

                return 0;
            }

            const auto unguarded = arguments.front() == "--unguarded";

            for (const auto name : arguments | std::views::drop(unguarded ? 1 : 0)) {
                const auto found = std::ranges::find(all, name, &Listed::name);

                if (found == all.end()) {
                    std::println(stderr, "no case is named {}", name);

                    return 2;
                }

                if (found->panic and not unguarded) {
                    if (not panics_alone(*found)) {
                        return 1;
                    }
                } else {
                    std::filesystem::remove_all(files::root());
                    found->run();
                }
            }

            return 0;
        }
    }

    void expect(const bool held, const std::string_view claim) {
        if (not held) {
            panic("expected {}", claim);
        }
    }
}

int main(const int count, const char* const* const values) {
    ::SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);

    const std::vector<std::string_view> arguments{values + 1, values + count};

    return crystal::testing::run(arguments);
}
