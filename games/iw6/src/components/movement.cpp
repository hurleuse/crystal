#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <ranges>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>

#include "core/bytes.hpp"
#include "core/log.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "core/vector.hpp"
#include "game/command.hpp"
#include "game/game.hpp"
#include "game/player.hpp"
#include "game/structs/assets.hpp"
#include "game/structs/client.hpp"
#include "game/structs/shared.hpp"
#include "memory/patch.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        using Dvars = Settings::Game::Dvars;
        using Patches = Settings::Game::Patches;

        struct Walk {
            float yaw;
            bool to_ledge;
        };

        constexpr auto upright = 0.001f;
        constexpr auto full_move = 127.0f;
        constexpr auto angle_step = 360.0f / 65536.0f;
        constexpr auto jump_button = 1u << 10u;
        constexpr auto step_height = 18.0f;
        constexpr auto foresight = 1000;

        std::optional<Walk> walking{};
        std::array<std::atomic<std::optional<std::int32_t>>, std::extent_v<decltype(game::ClientActive::cmds)>> steered{};

        [[nodiscard]] game::Contents passable(game::Contents mask, const Patches& patches) {
            if (patches.disable_player_collision) {
                mask = with_flag(mask, game::Contents::body, false);
            }

            if (patches.disable_barrier_clips) {
                const auto solid = reflect::flags_set_in<game::Contents>(patches.solid_clips);
                mask = with_flag(with_flag(mask, game::Contents::player_clip, false), solid);
            }

            return mask;
        }

        [[nodiscard]] constexpr std::array<char, 2> drive(const float turn) {
            const auto angle = turn * std::numbers::pi_v<float> / 180.0f;
            const std::array axes{std::cos(angle), -std::sin(angle)};
            const auto scale = full_move / std::ranges::max(axes | std::views::transform([](const float axis) {
                return std::abs(axis);
            }));

            std::array<char, 2> moves{};

            std::ranges::transform(axes, moves.begin(), [scale](const float axis) {
                return static_cast<char>(std::lround(axis * scale));
            });

            return moves;
        }

        static_assert(drive(0.0f) == std::array<char, 2>{127, 0} and drive(90.0f) == std::array<char, 2>{0, -127});
        static_assert(drive(-135.0f) == std::array<char, 2>{-127, 127});

        [[nodiscard]] bool leaves_ledge(game::Usercmd cmd) {
            auto state = game::cg.get()->predicted_player_state;
            auto pm = *game::cg_pmove.get();
            const auto frame = std::max(cmd.server_time - state.command_time, 1);
            const auto floor = state.origin[2] - step_height;
            pm.ps = &state;

            const auto times = std::views::iota(cmd.server_time, cmd.server_time + foresight)
                | std::views::stride(frame);

            for (const auto time : times) {
                cmd.server_time = time;
                pm.oldcmd = std::exchange(pm.cmd, cmd);
                game::pmove(&pm);

                if (state.ground_entity_num != game::entity_none or state.origin[2] < floor) {
                    break;
                }
            }

            return state.origin[2] < floor;
        }

        void walk_toward(const command::Console call, const bool to_ledge) {
            const auto words = call.args.subspan(1uz);
            const auto yaw = words.size() == 1uz ? from_decimal<float>(words.front()) : std::nullopt;

            if (not yaw and not words.empty()) {
                return log::warn("usage: {} [yaw]", call.args.front());
            }

            walking = yaw
                ? std::optional{Walk{
                    .yaw = *yaw,
                    .to_ledge = to_ledge,
                }}
                : std::nullopt;
        }

        struct Movement : Component<Movement> {
            struct Hooks {
                static void pmove(const auto next, game::Pmove* const pm) {
                    const auto& [dvars, patches] = settings<Dvars, Patches>();

                    pm->ps->gravity = dvars.gravity;
                    pm->tracemask = passable(pm->tracemask, patches);
                    next();
                }

                static void bg_check_prone_valid_mask(game::Contents& mask) {
                    mask = passable(mask, *settings<Patches>());
                }

                static void client_think_real_pmove(const auto next, game::Pmove* const pm) {
                    pm->ps->speed = settings<Dvars>()->speed;
                    next();
                }

                static bool jump_check(const auto next, game::Pmove* const pm, auto) {
                    auto& ps = *pm->ps;
                    const auto climbing = any_set<game::PmFlags::ladder>(ps.pm_flags);
                    const auto jumped = next();

                    if (jumped and climbing) {
                        const auto push = static_cast<float>(settings<Dvars>()->ladder_push);
                        const auto scale = push / *game::jump_ladder_push_speed.get();

                        for (auto& axis : std::span{ps.velocity}.first(2uz)) {
                            axis *= scale;
                        }
                    }

                    return jumped;
                }

                static float pm_cmd_scale_walk(const auto next, game::Pmove* const pm, game::Usercmd* const cmd) {
                    const auto forward = static_cast<float>(cmd->forwardmove);
                    const auto right = static_cast<float>(cmd->rightmove);

                    const auto steering = player::is_local(*pm->ps)
                        and std::ranges::contains(steered, std::optional{cmd->server_time}, [](const auto& time) {
                            return time.load(std::memory_order::acquire);
                        });

                    if (steering) {
                        auto ahead = *cmd;
                        ahead.forwardmove = static_cast<char>(full_move);
                        ahead.rightmove = 0;

                        return next(pm, &ahead) * full_move / std::hypot(forward, right);
                    }

                    const auto scale = next();

                    if (cmd->forwardmove >= 0) {
                        return scale;
                    }

                    const auto strafe = std::abs(right * *game::pm_strafe_speed_scale.get());
                    const auto stock = std::max(std::abs(forward * *game::pm_back_speed_scale.get()), strafe);
                    const auto wanted = std::max(std::abs(forward * settings<Dvars>()->back_speed_scale), strafe);

                    return scale * wanted / stock;
                }

                static void pm_player_trace(
                    const auto next,
                    game::Pmove* const pm,
                    game::Trace* const results,
                    const float* const start,
                    const float* const end,
                    const game::Bounds* const bounds,
                    const std::int32_t pass_entity,
                    const game::Contents mask
                ) {
                    next();

                    if (not settings<Patches>()->disable_barrier_clips) {
                        return;
                    }

                    game::Trace ladder{};
                    next(pm, &ladder, start, end, bounds, pass_entity, with_flags<game::Contents::player_clip>(mask));
                    const auto nearer = ladder.fraction < results->fraction;

                    if (nearer and any_set<game::SurfFlags::ladder>(ladder.surface_flags)) {
                        *results = ladder;
                    }
                }

                static void pm_check_ladder_move_traces(const auto next, auto, game::Trace* const results, auto...) {
                    next();

                    if (settings<Patches>()->climb_anything) {
                        results->surface_flags = with_flags<game::SurfFlags::ladder>(results->surface_flags);
                    }
                }

                static void pm_jitter_point_traces(const auto next, auto, game::Trace* const results, auto...) {
                    next();
                    results->startsolid = results->startsolid and not settings<Patches>()->elevators;
                }

                static void pm_check_duck_stand_trace(game::Trace& results) {
                    results.allsolid = results.allsolid and not settings<Patches>()->elevators;
                }

                static void pm_step_slide_move_step_down_trace(
                    const auto next,
                    auto,
                    game::Trace* const results,
                    auto...
                ) {
                    next();
                    results->walkable = results->walkable or settings<Patches>()->depatch_bounces;
                }

                static void pm_step_slide_move_clear_jumps(const auto next, game::PlayerState* const ps) {
                    const auto airborne = ps->ground_entity_num == game::entity_none
                        and not any_set<game::PmFlags::ladder>(ps->pm_flags);

                    if (not (airborne and settings<Patches>()->double_bounces)) {
                        next();
                    }
                }

                static game::Usercmd* cl_create_cmd(
                    const auto next,
                    game::Usercmd* const cmd,
                    const game::LocalClientNum client
                ) {
                    next();

                    if (game::cl_local_client_is_in_game(client) == 0) {
                        walking.reset();
                    }

                    const auto slot = static_cast<std::size_t>(game::cl.get()->cmd_number) % steered.size();
                    const auto time = walking ? std::optional{cmd->server_time} : std::nullopt;
                    steered[slot].store(time, std::memory_order::release);

                    if (walking) {
                        const auto& state = game::cg.get()->predicted_player_state;
                        const auto view = static_cast<float>(cmd->angles[1]) * angle_step + state.delta_angles[1];
                        std::tie(cmd->forwardmove, cmd->rightmove) = drive(walking->yaw - view);

                        if (walking->to_ledge and state.ground_entity_num != game::entity_none and leaves_ledge(*cmd)) {
                            cmd->buttons |= jump_button;
                            walking.reset();
                        }
                    }

                    return cmd;
                }

                static float jump_get_jump_height(const auto next) {
                    const auto height = next();

                    return height == *game::jump_default_height.get()
                        ? static_cast<float>(settings<Dvars>()->jump_height)
                        : height;
                }

                static void pm_project_velocity(
                    const auto next,
                    const float* const in,
                    const float* const normal,
                    float* const out
                ) {
                    const auto velocity = vector_at(in);
                    const auto plane = vector_at(normal);
                    const auto& [x, y, z] = velocity;
                    const auto flat = length_squared(planar(velocity));

                    if (std::abs(plane[2]) < upright or flat == 0.0f or not settings<Patches>()->all_angle_bounces) {
                        return next();
                    }

                    const auto lifted = -(x * plane[0] + y * plane[1]) / plane[2];
                    const auto scale = std::sqrt((z * z + flat) / (lifted * lifted + flat));

                    std::ranges::copy(Vector{x * scale, y * scale, lifted * scale}, out);
                }

                static void project_point_on_plane(const float* const, const float* const normal, float* const side) {
                    const auto vector = vector_at(normal);
                    const auto horizontal = planar_length(vector);
                    const auto inverse = 1.0f / (horizontal > 0.0f ? horizontal : 1.0f);

                    std::ranges::copy(Vector{-vector[1] * inverse, vector[0] * inverse, 0.0f}, side);
                }

                static void jump_apply_slowdown(const auto next, game::PlayerState* const ps) {
                    if (settings<Patches>()->disable_jump_slowdown) {
                        return game::jump_clear_state(ps);
                    }

                    next();
                }

                static void pm_crash_land(const auto next, auto, game::Pml* const pml) {
                    if (settings<Patches>()->disable_fall_damage) {
                        auto& surface = pml->ground_trace.surface_flags;
                        surface = with_flags<game::SurfFlags::no_damage>(surface);
                    }

                    next();
                }

                static std::int32_t stuck_in_client(const auto next) {
                    return settings<Patches>()->disable_player_collision ? 0 : next();
                }
            };

            struct Commands {
                static void walk(const command::Console call) {
                    walk_toward(call, false);
                }

                static void walk_jump(const command::Console call) {
                    walk_toward(call, true);
                }
            };

            static void post_unpack() {
                memory::skip(game::pm_ladder_move_pitch_scale);
            }
        };
    }
}
