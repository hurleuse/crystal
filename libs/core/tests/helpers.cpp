namespace crystal {
    namespace {
        constinit int depth{};

        struct Helpers : testing::Suite<Helpers> {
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
