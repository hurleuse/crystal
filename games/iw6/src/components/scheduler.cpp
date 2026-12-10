#include <algorithm>
#include <chrono>
#include <thread>

#include "component/component.hpp"
#include "core/stopwatch.hpp"
#include "game/game.hpp"
#include "plan.hpp"
#include "tasks.hpp"

namespace crystal {
    namespace {
        struct Scheduler : Component<Scheduler> {
            struct Hooks {
                // Com_Frame is virtualised and this is the only function it leaves outside: one jump into the
                // protected section, called once per frame on the main thread.
                static void com_frame_try_block_function(const auto next) {
                    static Stopwatch watch{};

                    component::run(Stage::main_frame);
                    tasks::main.run(watch.lap());
                    next();
                }

                // G_RunFrame calls SV_ScrUpdateAgents once, after it has set the thread's bgs_t pointer and
                // before the first Scr_RunCurrentThreads: entity and script calls are legal from here.
                static void sv_scr_update_agents(const auto next) {
                    const std::chrono::milliseconds elapsed{std::max(game::level.get()->frametime, 0)};

                    component::run(Stage::server_frame);
                    tasks::server.run(elapsed);
                    next();
                }
            };

            static void post_unpack() {
                // Started here and not at post_start: a thread only gets the game's TLS values once the host has
                // loaded the game.
                std::thread{[] {
                    tasks::background.serve();
                }}.detach();
            }
        };
    }
}
