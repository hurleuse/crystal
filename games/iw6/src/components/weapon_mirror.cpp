#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <utility>

#include "core/error.hpp"
#include "core/ranges.hpp"
#include "core/scope.hpp"
#include "core/scoped_value.hpp"
#include "game/game.hpp"
#include "game/structs/assets.hpp"
#include "game/structs/client.hpp"
#include "game/structs/render.hpp"
#include "game/structs/shared.hpp"
#include "game/weapon.hpp"
#include "gui/d3d11/api.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        using game::WeapAnimFiles;
        using Mode = Settings::AnimationMirror::Mode;

        constexpr auto depth_hack = 1u;
        std::array<std::atomic<bool>, 2uz> mirrored_frames{};
        thread_local const game::GfxCmdBufContext* mirrored_draw{};

        [[nodiscard]] std::optional<std::size_t> frame_slot(const game::GfxBackEndData* const frame) {
            if (frame == game::gfx_back_end_frame_a.get()) {
                return 0uz;
            }

            if (frame == game::gfx_back_end_frame_b.get()) {
                return 1uz;
            }

            return std::nullopt;
        }

        [[nodiscard]] WeapAnimFiles dominant_animation(const game::XAnimTree& tree) {
            const auto* const info = game::x_anim_info.get();
            auto dominant = WeapAnimFiles::root;
            auto weight = 0.0f;

            if (tree.children != 0u) {
                for (auto child = info[tree.children].children; child != 0u; child = info[child].next) {
                    const auto& node = info[child];
                    const auto animation = static_cast<WeapAnimFiles>(node.anim_index);

                    if (animation > WeapAnimFiles::root and animation < WeapAnimFiles::ads_up and node.weight > weight) {
                        dominant = animation;
                        weight = node.weight;
                    }
                }
            }

            return dominant;
        }

        [[nodiscard]] bool mirror_view_weapon(const game::PlayerState& state) {
            const auto& [weapons] = settings<Settings::Weapons>();
            const auto weapon = weapon::armed(game::bg_get_viewmodel_weapon(&state));

            if (not weapon or weapons.variants.empty()) {
                return false;
            }

            std::array<char, 1024uz> name{};
            const auto entry = lookup(weapons.variants, weapon::variant_into(*weapon, name));

            if (not entry) {
                return false;
            }

            const auto& [mode, selected] = entry->animation_mirror;

            if (mode != Mode::selected) {
                return mode == Mode::all;
            }

            if (selected.empty()) {
                return false;
            }

            const auto hands = std::to_underlying(game::bg_player_last_weapon_hand_for_view_weapon(&state)) + 1;

            return std::ranges::any_of(weapon::hands | std::views::take(hands), [&selected](const auto hand) {
                const auto* const tree = weapon::view_model_tree(hand);

                return tree and std::ranges::contains(selected, dominant_animation(*tree));
            });
        }

        struct DrawCall {
            game::GfxDrawCallback* draw;
            const void* args;

            static void mirrored(const void* const opaque, const game::GfxCmdBufContext context) {
                const auto& call = *static_cast<const DrawCall*>(opaque);
                const ScopedValue draw_context{mirrored_draw, &context};

                call.draw(call.args, context);
            }
        };

        struct WeaponMirror : Component<WeaponMirror> {
            struct Hooks {
                static const game::GfxBackEndData* r_toggle_smp_frame(const auto next) {
                    const auto* const frame = next();
                    const auto slot = frame_slot(frame);

                    if (slot) {
                        mirrored_frames[*slot].store(false, std::memory_order_relaxed);
                    }

                    return frame;
                }

                static void cg_add_view_weapon(const auto next, auto) {
                    if (const auto slot = frame_slot(*game::front_end_data_out.get())) {
                        mirrored_frames[*slot].store(
                            mirror_view_weapon(game::cg.get()->predicted_player_state),
                            std::memory_order_relaxed
                        );
                    }

                    next();
                }

                static std::int32_t r_draw_call(
                    const auto next,
                    game::GfxDrawCallback* const draw,
                    const void* const args,
                    game::GfxCmdBufSourceState* const source,
                    const game::GfxSceneDef* const scene,
                    const game::GfxViewParms* const view,
                    game::GfxDrawCallOutput* const output
                ) {
                    const auto& command_source = *checked<NonNull>(source);
                    const auto slot = frame_slot(command_source.data);

                    if (not slot or not mirrored_frames[*slot].load(std::memory_order_relaxed)) {
                        return next();
                    }

                    const DrawCall call{draw, args};

                    return next(DrawCall::mirrored, &call, source, scene, view, output);
                }

                static void r_derive_projection_matrix_depth_hack(game::GfxCmdBufSourceState* const source) {
                    if (mirrored_draw and mirrored_draw->source == source) {
                        for (auto& row : source->projection) {
                            row[0] = -row[0];
                        }
                    }
                }

                static void r_draw_indexed_primitive(
                    const auto next,
                    game::GfxCmdBufState* const state,
                    const game::GfxDrawPrimArgs*
                ) {
                    if (not mirrored_draw or mirrored_draw->state != state
                        or (mirrored_draw->source->render_flags & depth_hack) == 0u) {
                        return next();
                    }

                    // The engine's rasterizer table pairs front and back culling at otherwise identical settings.
                    const auto& rasterizers = *game::gfx_rasterizer_states.get();
                    const auto index = rasterizers | index_of(state->rasterizer);

                    if (not index or (*index & 2uz) == 0uz) {
                        return next();
                    }

                    auto& context = *checked<NonNull>(state->context);
                    auto* const stock = state->rasterizer;
                    context.RSSetState(rasterizers[*index ^ 1uz]);
                    const scope_exit restore{[&context, stock] { context.RSSetState(stock); }};
                    next();
                }
            };
        };
    }
}
