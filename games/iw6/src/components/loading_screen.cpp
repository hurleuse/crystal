#include <chrono>
#include <windows.h>

#include "game/game.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        std::chrono::steady_clock::time_point last_remote_screen_update{};
        auto skipped_remote_screen_update = false;

        struct LoadingScreen : Component<LoadingScreen> {
            struct Hooks {
                static void rb_remote_screen_update_screen(const auto next) {
                    const auto now = std::chrono::steady_clock::now();
                    skipped_remote_screen_update = now - last_remote_screen_update < std::chrono::milliseconds{16};

                    if (not skipped_remote_screen_update) {
                        last_remote_screen_update = now;
                        next();
                    }
                }

                static BOOL rb_remote_screen_update_wake_stream(const auto next) {
                    const auto result = next();

                    // CS 43 is unlocked between remote loading frames, so yielding lets the DB thread flush images.
                    if (skipped_remote_screen_update and *game::r_remote_screen_update_nesting.get() != 0) {
                        ::Sleep(1u);
                    }

                    return result;
                }
            };
        };
    }
}
