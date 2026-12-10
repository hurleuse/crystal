#include <algorithm>
#include <array>
#include <optional>
#include <ranges>
#include <span>
#include <tuple>
#include <utility>

#include "components/weapon_handling.hpp"
#include "core/scoped_value.hpp"
#include "core/vector.hpp"
#include "game/game.hpp"
#include "game/structs/assets.hpp"
#include "game/structs/shared.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        constexpr std::array swaying{&game::WeaponMovementState::sway_angles, &game::WeaponMovementState::sway_origin};

        thread_local std::optional<std::array<Vector, swaying.size()>> tracked{};

        [[nodiscard]] bool scoped(const game::PlayerState& state) {
            const std::tuple held{game::bg_get_viewmodel_weapon(&state), game::bg_using_alternate(&state)};

            return std::apply(game::bg_is_aim_down_sight, held)
                and std::apply(game::bg_get_overlay, held)->reticle != game::WeapOverlayReticle::none;
        }

        // The reset BG_CalculateWeaponMovement_Sway does for dual-FOV scopes: sway_view_angles holds the view angles
        // the next sway is measured from, not a sway.
        void steady(game::WeaponMovementState& movement) {
            for (const auto member : swaying) {
                std::ranges::fill(movement.*member, 0.0f);
            }

            std::ranges::copy(movement.ps->viewangles, movement.sway_view_angles);
        }

        void place(game::WeaponMovementState& movement, const std::span<const Vector> sway, const float scale) {
            for (const auto& [member, vector] : std::views::zip(swaying, sway)) {
                std::ranges::copy(vector * scale, movement.*member);
            }
        }

        struct WeaponSway : Component<WeaponSway> {
            struct Hooks {
                static void bg_calculate_weapon_movement_sway(
                    const auto next,
                    game::WeaponMovementState* const movement
                ) {
                    const auto& state = *movement->ps;

                    if (weapon_handling::fires_aimed(state)) {
                        return steady(*movement);
                    }

                    if (not scoped(state)) {
                        return next();
                    }

                    auto hip = state;
                    hip.weap_common.f_weapon_pos_frac = 0.0f;

                    {
                        const ScopedValue _{movement->ps, static_cast<const game::PlayerState*>(&hip)};
                        next();
                    }

                    tracked = std::apply([movement](const auto... member) {
                        return std::array{vector_at(movement->*member)...};
                    }, swaying);

                    place(*movement, *tracked, 1.0f - state.weap_common.f_weapon_pos_frac);
                }

                static void bg_calculate_weapon_movement(
                    const auto next,
                    game::WeaponMovementState* const movement,
                    auto...
                ) {
                    next();

                    if (const auto sway = std::exchange(tracked, std::nullopt)) {
                        place(*movement, *sway, 1.0f);
                    }
                }
            };
        };
    }
}
