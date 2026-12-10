#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <utility>

#include "core/bytes.hpp"
#include "core/ranges.hpp"
#include "core/scoped_value.hpp"
#include "core/vector.hpp"
#include "game/game.hpp"
#include "game/structs/assets.hpp"
#include "game/structs/client.hpp"
#include "game/structs/shared.hpp"
#include "memory/patch.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        constexpr std::array iw6_lunge_rules{
            game::bg_aim_assist_apply_auto_melee_extended_range,
            game::pm_weapon_process_state_melee_miss_anim,
            game::fire_weapon_melee_miss,
        };

        constexpr std::uint32_t fire_melee = 47;
        constexpr std::uint32_t fire_melee_charge = 48;
        constexpr std::uint32_t fire_melee_charge_crouched = 49;
        constexpr std::int32_t melee_charge_anim = 11;
        constexpr std::int32_t melee_charge_crouched_anim = 14;
        // PM_MeleeChargeUpdate also ends a charge on these.
        constexpr std::int32_t charge_breaking_e_flags = 0x3800;
        constexpr std::int32_t charge_breaking_other_flags = 0x800;
        // IW4's player_meleeRange, player_meleeWidth and player_meleeHeight.
        constexpr float iw4_melee_range = 64.0f;
        constexpr float iw4_melee_extent = 10.0f;

        game::AimAssistGlobals lunge_targets{};
        thread_local bool iw4_melee_fired = false;

        [[nodiscard]] bool lunges(const game::Weapon weapon, const bool alternate) {
            return not game::bg_weapon_def(weapon, alternate)->melee_override_values;
        }

        [[nodiscard]] bool lunges(const game::PlayerState& ps) {
            return lunges(ps.weap_common.weapon, game::bg_using_alternate(&ps));
        }

        [[nodiscard]] bool charging(const game::PlayerState& ps) {
            return any_set<game::PmFlags::melee_charge>(ps.pm_flags);
        }

        [[nodiscard]] bool lunging(const game::PlayerState& ps) {
            return lunges(ps) and charging(ps) and ps.melee_charge_time > 0;
        }

        [[nodiscard]] bool can_charge(const game::PlayerState& ps) {
            return ps.pm_type == game::PmType::normal
                and (std::to_underlying(ps.e_flags) & charge_breaking_e_flags) == 0
                and (ps.other_flags & charge_breaking_other_flags) == 0
                and not any_set<game::PmFlags::mantle, game::PmFlags::ladder, game::PmFlags::sliding>(ps.pm_flags);
        }

        // PM_WeaponHasChargeMelee, which PC inlines into PM_Weapon_MeleeUseChargeAnim.
        [[nodiscard]] bool has_charge_melee(const game::Pmove& pm) {
            const auto& ps = *pm.ps;
            std::int32_t time{};
            std::int32_t delay{};
            game::bg_get_melee_charge_time(
                &ps,
                game::bg_using_alternate(&ps),
                ps.weap_common.last_weapon_hand == game::PlayerHandIndex::left,
                &time,
                &delay,
                game::WeapAnimFiles::melee_hit
            );

            return time > 0
                and game::bg_view_model_anim_exists(
                    &ps,
                    game::WeapAnimFiles::melee_fatal,
                    game::PlayerHandIndex::right,
                    pm.handler
                ) != 0;
        }

        void start_lunge(const game::Pmove& pm) {
            auto& ps = *pm.ps;
            const auto delay = static_cast<float>(ps.weap_state[0].weapon_delay) * 0.001f;
            Vector target{};
            const auto found = delay > 0.0f and game::pm_melee_get_entity_origin_velocity(&pm, target.data(), nullptr);
            const auto toward = planar(target - vector_at(ps.origin));
            const auto distance = length(toward);

            if (not found or distance <= 0.0f) {
                return game::pm_melee_charge_clear(&ps);
            }

            const auto speed = static_cast<float>(ps.melee_charge_dist) / delay * 2.0f;
            std::ranges::copy_n((toward * (speed / distance)).begin(), 2, ps.velocity);
            ps.melee_charge_time = ps.weap_state[0].weapon_delay;
        }

        void lunge_move(game::Pmove& pm, game::Pml& pml, const bool airborne) {
            auto& ps = *pm.ps;
            const auto velocity = vector_at(ps.velocity);
            const auto speed = length(velocity);
            const auto direction = speed > 0.0f ? velocity / speed : Vector{};
            const auto remaining = static_cast<float>(ps.melee_charge_time) * 0.001f;
            const auto slowed = std::max(speed - speed / remaining * pml.frametime, 0.0f);

            std::ranges::copy(direction * ((slowed + speed) * 0.5f), ps.velocity);
            game::pm_project_velocity(ps.velocity, pml.ground_trace.normal, ps.velocity);

            if (ps.velocity[0] != 0.0f or ps.velocity[1] != 0.0f) {
                game::pm_step_slide_move(&pm, &pml, 0, 1);
            }

            std::ranges::copy(direction * slowed, ps.velocity);

            if (ps.melee_charge_time <= pml.msec) {
                game::pm_melee_charge_clear(&ps);
            } else {
                ps.melee_charge_time -= pml.msec;
            }

            // IW4's PM_SetMovementDir reads the displacement; BG_UpdateMovementDir reads the wish direction.
            std::ranges::copy(planar(direction), pml.wishdir);
            game::bg_update_movement_dir(&pm, &pml, airborne);
        }

        struct Melee : Component<Melee> {
            struct Hooks {
                static void aim_assist_update_screen_targets(const auto next, auto...) {
                    lunge_targets.aa_shared_glob.screen_target_count = 0;
                    next();
                }

                static void aim_assist_update_screen_targets_add(
                    const auto next,
                    auto,
                    const game::AimScreenTarget* const target
                ) {
                    next(&lunge_targets, target);
                }

                static game::AimScreenTarget* bg_aim_assist_apply_auto_melee_best_target(
                    const auto next,
                    game::AimAssistSharedGlobals* const globals,
                    const float range,
                    const float width,
                    const float height
                ) {
                    const auto local = globals == &game::aim_assist_globals.get()->aa_shared_glob;

                    return next(local ? &lunge_targets.aa_shared_glob : globals, range, width, height);
                }

                static float bg_get_melee_auto_aim_range(
                    const auto next,
                    auto,
                    const game::Weapon weapon,
                    const bool alternate
                ) {
                    return lunges(weapon, alternate)
                        ? static_cast<float>(settings<Settings::Game::Dvars>()->lunge_range)
                        : next();
                }

                static void bg_aim_assist_apply_auto_melee_charge_stance(
                    game::PmFlags& flags,
                    const game::AimAssistSharedPlayerState* const& player
                ) {
                    if (lunges(player->weapon, any_set<game::PlayerWeaponFlags::alternate>(player->weap_flags))) {
                        flags = with_flag(game::PmFlags{}, game::PmFlags::prone, any_set<game::PmFlags::prone>(flags));
                    }
                }

                static void pm_melee_charge_start(const auto next, game::Pmove* const pm, auto) {
                    auto& ps = *pm->ps;

                    if (not lunges(ps)) {
                        next();
                    } else if (
                        ps.ground_entity_num == game::entity_none or pm->cmd.melee_charge_dist == 0
                        or pm->cmd.melee_charge_ent == game::entity_none
                    ) {
                        game::pm_melee_charge_clear(&ps);
                    } else {
                        ps.pm_flags = with_flags<game::PmFlags::melee_charge>(ps.pm_flags);
                        ps.melee_charge_ent = pm->cmd.melee_charge_ent;
                        ps.melee_charge_dist = pm->cmd.melee_charge_dist;
                        ps.melee_charge_time = 0;
                    }
                }

                static void pm_melee_charge_update(const auto next, game::Pmove* const pm, auto) {
                    auto& ps = *pm->ps;

                    if (not lunges(ps)) {
                        next();
                    } else if (not charging(ps) or not can_charge(ps)) {
                        game::pm_melee_charge_clear(&ps);
                    } else if (ps.melee_charge_time == 0) {
                        start_lunge(*pm);
                    }
                }

                static void pm_walk_move(const auto next, game::Pmove* const pm, game::Pml* const pml) {
                    lunging(*pm->ps) ? lunge_move(*pm, *pml, false) : next();
                }

                static void pm_air_move(const auto next, game::Pmove* const pm, game::Pml* const pml) {
                    lunging(*pm->ps) ? lunge_move(*pm, *pml, true) : next();
                }

                static std::int32_t pm_weapon_check_for_off_hand_lock_view(
                    const auto next,
                    const game::PlayerState* const ps,
                    auto
                ) {
                    return lunges(*ps) ? 0 : next();
                }

                static bool pm_weapon_melee_use_charge_anim(const auto next, game::Pmove* const pm) {
                    const auto& ps = *pm->ps;

                    if (not lunges(ps)) {
                        return next();
                    }

                    return charging(ps)
                        and ps.melee_charge_ent != game::entity_none
                        and static_cast<float>(ps.melee_charge_dist) > iw4_melee_range
                        and has_charge_melee(*pm);
                }

                static void pm_weapon_melee_init(const auto next, auto, auto, game::PlayerState* const ps, auto) {
                    next();

                    if (not lunges(*ps) or ps->weap_state[0].weapon_state != game::WeaponState::melee_fire) {
                        return;
                    }

                    const auto dual = ps->weap_common.last_weapon_hand == game::PlayerHandIndex::left;
                    std::int32_t time{};
                    std::int32_t delay{};
                    game::bg_get_melee_time(ps, game::bg_using_alternate(ps), dual, &time, &delay);

                    for (auto& hand : std::span{ps->weap_state}.first(dual ? 2 : 1)) {
                        hand.weapon_state = game::WeaponState::melee_wait_for_result;
                        hand.weapon_delay = delay;
                    }
                }

                static void pm_weapon_melee_init_fire(const auto next, game::PlayerState* const ps, auto) {
                    if (not lunges(*ps)) {
                        next();
                    }
                }

                static void pm_weapon_process_state_melee_result(
                    game::PlayerState*& ps,
                    const game::PlayerHandIndex& hand
                ) {
                    if (hand != game::PlayerHandIndex::right or not lunges(*ps)) {
                        return;
                    }

                    const auto animation = ps->weap_state[0].weap_anim & ~game::weap_anim_toggle;
                    const auto event = animation == melee_charge_anim ? fire_melee_charge
                        : animation == melee_charge_crouched_anim ? fire_melee_charge_crouched
                        : fire_melee;

                    game::pm_add_event(ps, event);
                }

                static void handle_client_event(const auto next, auto, auto, const std::uint32_t event, auto...) {
                    const ScopedValue _{
                        iw4_melee_fired,
                        one_of(event, fire_melee, fire_melee_charge, fire_melee_charge_crouched),
                    };

                    next();
                }

                static float fire_weapon_melee_range(
                    const auto next,
                    auto,
                    const game::Weapon weapon,
                    const bool alternate
                ) {
                    return iw4_melee_fired and lunges(weapon, alternate) ? iw4_melee_range : next();
                }

                static float fire_weapon_melee_width(const auto next, const game::Weapon weapon, const bool alternate) {
                    return iw4_melee_fired and lunges(weapon, alternate) ? iw4_melee_extent : next();
                }

                static float fire_weapon_melee_height(
                    const auto next,
                    const game::Weapon weapon,
                    const bool alternate
                ) {
                    return iw4_melee_fired and lunges(weapon, alternate) ? iw4_melee_extent : next();
                }
            };

            static void post_unpack() {
                std::ranges::for_each(iw6_lunge_rules, memory::skip);
            }
        };
    }
}
