#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <meta>
#include <ranges>
#include <set>
#include <string_view>
#include <vector>

#include "component/component.hpp"
#include "core/reflect.hpp"
#include "testing/testing.hpp"

namespace crystal::tested {
    enum class Stage {
        early,
        late,
        frame,
        idle,
    };

    inline std::vector<int (*)()> counters{};
    inline std::set<std::string_view> named{};
    inline std::vector<Stage> ran{};
    inline std::size_t named_at_early{};

    namespace facets {
        struct Names {
            template<typename Entries>
            static void install() {
                template for (constexpr auto entry : reflect::functions<Entries>) {
                    named.insert(std::meta::identifier_of(entry));
                }
            }
        };

        struct Counters : component::AppendedTo<counters> {};
    }

    struct Plan {
        using Stage = tested::Stage;

        static constexpr auto facets = ^^tested::facets;

        static constexpr auto order = std::to_array<component::Facet<Stage>>({
            {"Names", Stage::early},
            {"Counters", Stage::late},
        });
    };
}

namespace crystal {
    namespace {
        using tested::Stage;

        template<typename T>
        using Component = component::Registered<tested::Plan, T>;

        struct Sample : Component<Sample> {
            struct Names {
                static void first() {}
            };

            struct Counters {
                static int one() {
                    return 1;
                }

                static int two() {
                    return 2;
                }
            };

            static void early() {
                tested::ran.push_back(Stage::early);
                tested::named_at_early = tested::named.size();
            }

            static void frame() {
                tested::ran.push_back(Stage::frame);
            }
        };

        struct Other : Component<Other> {
            struct Names {
                static void second() {}
            };

            struct Counters {
                static int three() {
                    return 3;
                }
            };
        };

        struct Registry : testing::Suite<Registry> {
            [[=testing::Panics{"component key late is already registered"}]]
            static void a_second_provider_for_the_same_key_panics() {
                struct Provider {
                    static void late() {}
                };
                static reflect::EnumArray<Stage, void (*)()> slots{};
                using Install = component::KeyedInto<slots>;
                Install::install<Provider>();
                Install::install<Provider>();
            }

            static void a_facet_is_installed_at_the_stage_the_plan_gives_it() {
                component::run(Stage::early);
                testing::expect_equal(tested::named, std::set<std::string_view>{"first", "second"});
                testing::expect(tested::counters.empty(), "no counters yet");

                component::run(Stage::late);
                testing::expect_equal(tested::named.size(), 2uz);
                testing::expect_equal(tested::counters.size(), 3uz);
            }

            static void every_component_of_the_executable_is_reached() {
                component::run(Stage::late);

                const auto counted = tested::counters | std::views::transform([](int (*const counter)()) {
                    return counter();
                });

                testing::expect_equal(std::ranges::fold_left(counted, 0, std::plus{}), 6);
            }

            static void a_stage_runs_the_functions_named_after_it() {
                component::run(Stage::frame);
                component::run(Stage::idle);

                testing::expect_equal(tested::ran, std::vector{Stage::frame});
            }

            static void every_facet_of_a_stage_is_installed_before_its_functions_run() {
                component::run(Stage::early);

                testing::expect_equal(tested::named_at_early, 2uz);
            }
        };
    }
}
