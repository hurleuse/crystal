#include <algorithm>
#include <array>
#include <cstdint>
#include <meta>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "components/weapon_handling.hpp"
#include "core/bytes.hpp"
#include "core/ranges.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "game/game.hpp"
#include "game/player.hpp"
#include "game/structs/assets.hpp"
#include "game/structs/shared.hpp"
#include "game/weapon.hpp"
#include "memory/hook.hpp"
#include "memory/patch.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        using game::WeapAnimFiles;
        using Chosen = gui::menu::Bound<std::optional<Settings::Cut>>;
        using FireAnims = std::pair<game::WeaponAnimNumber, game::WeaponAnimNumber>;

        struct Blend {
            game::Weapon weapon;
            Settings::Shax shax;
            float seen{};
        };

        // PM_Weapon_GetFireWeaponAnim takes the second of each pair when BG_UseADSFireAnim holds.
        constexpr auto aimed_fire_anims = std::to_array<FireAnims>({
            {game::WeaponAnimNumber::attack, game::WeaponAnimNumber::ads_attack},
            {game::WeaponAnimNumber::attack_lastshot, game::WeaponAnimNumber::ads_attack_lastshot},
        });

        constexpr auto akimbo_triggers = 0x40000000u;
        constexpr auto melee_button = 1u << 2u;
        constexpr auto force_idle_transition = 0.5f;

        reflect::EnumArray<game::PlayerHandIndex, std::optional<Blend>> blends{};

        template<std::meta::info... Path>
        [[nodiscard]] auto variant_value(const Settings::Weapons& weapons, const game::Weapon weapon) {
            using Value = std::remove_cvref_t<decltype(reflect::field_at<Path...>(std::declval<Settings::Variant&>()))>;

            if (weapons.variants.empty()) {
                return Value{};
            }

            std::array<char, 1024uz> buffer{};
            const auto entry = lookup(weapons.variants, weapon::variant_into(weapon, buffer));

            return entry ? reflect::field_at<Path...>(*entry) : Value{};
        }

        template<std::meta::info... Path>
        [[nodiscard]] auto preference(const std::string& name) {
            using Value = std::remove_cvref_t<decltype(reflect::field_at<Path...>(std::declval<Settings::Variant&>()))>;

            return gui::menu::Bound<Value>{
                .get = [name] {
                    const auto& [weapons] = settings<Settings::Weapons>();
                    const auto entry = lookup(weapons.variants, name);

                    return entry ? reflect::field_at<Path...>(*entry) : Value{};
                },
                .set = [name](const Value& value) {
                    edit_settings([&](Settings::Weapons& weapons) {
                        reflect::field_at<Path...>(weapons.variants[name]) = value;
                    });
                },
            };
        }

        template<std::meta::info Behaviour>
        [[nodiscard]] bool handled(const game::PlayerState& state, const game::Weapon weapon) {
            if (not player::is_local(state)) {
                return false;
            }

            const auto& [weapons] = settings<Settings::Weapons>();

            return weapons.all.[: Behaviour :]
                or variant_value<^^Settings::Variant::handling, Behaviour>(weapons, weapon);
        }

        [[nodiscard]] bool firing(const game::PlayerActiveWeaponState& hand) {
            return hand.weapon_state == game::WeaponState::firing;
        }

        void aim_fire(game::PlayerState& state) {
            state.weap_common.f_weapon_pos_frac = 1.0f;

            for (auto& hand : state.weap_state | std::views::filter(firing)) {
                const auto toggle = hand.weap_anim & game::weap_anim_toggle;
                const auto playing = static_cast<game::WeaponAnimNumber>(hand.weap_anim & ~game::weap_anim_toggle);

                if (const auto aimed = aimed_fire_anims | find(playing, &FireAnims::first)) {
                    hand.weap_anim = toggle | std::to_underlying(aimed->second);
                }
            }
        }

        [[nodiscard]] std::vector<gui::menu::Row> animation_rows(const std::string_view leading, const Chosen& cut) {
            auto present = reflect::enumerators<WeapAnimFiles>
                | std::views::filter([](const WeapAnimFiles animation) {
                    return animation > WeapAnimFiles::root
                        and animation < WeapAnimFiles::ads_up
                        and weapon::anim_parts(animation) != nullptr;
                })
                | std::ranges::to<std::vector>();

            std::ranges::stable_partition(present, [leading](const WeapAnimFiles animation) {
                return reflect::enum_name(animation).value().contains(leading);
            });

            const auto frame = cut.get().value_or(Settings::Cut{}).frame;
            std::vector<gui::menu::Option<std::optional<Settings::Cut>>> options{};
            options.reserve(present.size() + 1uz);
            options.push_back({
                .value = std::nullopt,
                .label = std::string{gui::menu::none_label},
            });

            for (const auto animation : present) {
                const Settings::Cut picked{
                    .animation = animation,
                    .frame = std::min(frame, weapon::frame_count(animation)),
                };

                options.push_back({
                    .value = picked,
                    .label = titled(reflect::enum_name(animation).value()),
                });
            }

            return gui::menu::marked(cut, std::move(options));
        }

        [[nodiscard]] std::vector<gui::menu::Row> mirror_rows(const game::Weapon weapon, const std::string& name) {
            using Mirror = Settings::AnimationMirror;
            auto mode = preference<^^Settings::Variant::animation_mirror, ^^Mirror::mode>(name);
            const auto selected = mode.get() == Mirror::Mode::selected;
            std::vector<gui::menu::Row> rows{};
            rows.emplace_back("Mode", gui::menu::choice(std::move(mode)));

            if (not selected) {
                return rows;
            }

            game::PlayerWeaponAnimArrays normal{};
            game::PlayerWeaponAnimArrays left{};
            game::bg_build_weapon_anim_arrays(weapon, false, normal.normal_anim_array, normal.alt_anim_array);
            game::bg_build_weapon_anim_arrays(weapon, true, left.normal_anim_array, left.alt_anim_array);

            const auto base_animations = reflect::enumerators<WeapAnimFiles>
                | std::views::drop(1)
                | std::views::take(std::to_underlying(WeapAnimFiles::ads_up) - 1);

            for (const auto animation : base_animations) {
                const auto index = std::to_underlying(animation);

                if (normal.normal_anim_array[index] or normal.alt_anim_array[index]
                    or left.normal_anim_array[index] or left.alt_anim_array[index]) {
                    rows.emplace_back(titled(reflect::enum_name(animation).value()), gui::menu::Toggle{.state = {
                        .get = [name, animation] {
                            const auto& [weapons] = settings<Settings::Weapons>();
                            const auto entry = lookup(weapons.variants, name);

                            return entry and std::ranges::contains(entry->animation_mirror.selected, animation);
                        },
                        .set = [name, animation](const bool enabled) {
                            edit_settings([&](Settings::Weapons& weapons) {
                                auto& choices = weapons.variants[name].animation_mirror.selected;

                                if (not enabled) {
                                    std::erase(choices, animation);
                                } else if (not std::ranges::contains(choices, animation)) {
                                    choices.push_back(animation);
                                }
                            });
                        },
                    }});
                }
            }

            return rows;
        }

        [[nodiscard]] std::vector<gui::menu::Row> cut_rows(
            const std::string_view title,
            const std::string_view leading,
            Chosen cut
        ) {
            const auto current = cut.get();
            const auto has_frame = current and weapon::anim_parts(current->animation) != nullptr;
            std::vector<gui::menu::Row> rows{};

            if (not has_frame) {
                rows.push_back(gui::menu::submenu(std::string{title}, [leading, cut = std::move(cut)] {
                    return animation_rows(leading, cut);
                }));

                return rows;
            }

            rows.push_back(gui::menu::submenu(std::string{title}, [leading, cut] {
                return animation_rows(leading, cut);
            }));

            const auto last = static_cast<float>(weapon::frame_count(current->animation));
            auto frame = gui::menu::adapted<float>(
                std::move(cut),
                [](const std::optional<Settings::Cut>& chosen) {
                    return static_cast<float>(chosen->frame);
                },
                [](std::optional<Settings::Cut> chosen, const float value) {
                    chosen->frame = static_cast<int>(value);

                    return chosen;
                }
            );

            rows.emplace_back(
                formatted("{} Frame", title),
                gui::menu::Slider{
                    .value = std::move(frame),
                    .range = {
                        .min = 0.0f,
                        .max = last,
                        .step = 1.0f,
                    },
                }
            );

            return rows;
        }

        void instashoot(game::Pmove& move) {
            auto& state = *move.ps;
            const auto weapon = state.weap_common.weapon;
            const auto buttons = move.cmd.buttons;
            const auto akimbo = buttons & akimbo_triggers;
            using enum game::WeaponState;
            auto pressed = std::views::filter(weapon::hands, [&state, weapon, buttons, akimbo](const auto hand) {
                const auto lifting = one_of(weapon::active(state, hand).weapon_state, raising, raising_altswitch);

                return lifting and (buttons & game::pm_get_weapon_fire_button(&state, weapon, hand, akimbo)) != 0u;
            });

            if (std::ranges::empty(pressed) or not handled<^^Settings::Handling::instashoot>(state, weapon)) {
                return;
            }

            for (const auto hand : pressed) {
                weapon::make_ready(weapon::active(state, hand));
            }
        }

        void play_shax(
            const game::LocalClientNum client,
            const game::Weapon weapon,
            const game::PlayerHandIndex hand,
            const Settings::Cut& shax,
            const WeapAnimFiles previous,
            const float transition
        ) {
            const auto frames = weapon::frame_count(shax.animation);

            memory::original<game::start_weapon_anim>(client, weapon, hand, shax.animation, previous, transition);

            game::x_anim_set_time(
                weapon::view_model_tree(hand),
                static_cast<std::uint32_t>(shax.animation),
                static_cast<float>(std::min(shax.frame, frames)) / static_cast<float>(frames)
            );
        }

        struct WeaponHandling : Component<WeaponHandling> {
            struct Hooks {
                // PM_Weapon lerps the ADS fraction before its state machine fires, and PmoveSingle lerps nothing after it,
                // so the shot is aimed here rather than in PM_UpdateAimDownSightLerp.
                static void pm_weapon(const auto next, game::Pmove* const move, auto) {
                    instashoot(*move);
                    next();

                    if (weapon_handling::fires_aimed(*move->ps)) {
                        aim_fire(*move->ps);
                    }
                }

                static void pm_begin_weapon_change(
                    const auto next,
                    game::Pmove* const move,
                    const game::Weapon weapon,
                    const bool alternate,
                    const bool quick,
                    std::uint32_t* const seed
                ) {
                    auto& state = *move->ps;
                    const auto held = state.weap_common.weapon;
                    const auto hasty = quick or handled<^^Settings::Handling::always_quick_swap>(state, held);
                    const auto anims = std::to_array(state.weap_state);
                    const auto swapping = any_set<game::PmFlags::sprinting>(state.pm_flags)
                        and handled<^^Settings::Handling::sprint_swaps>(state, held);

                    next(move, weapon, alternate, hasty, seed);

                    if (swapping) {
                        for (auto&& [active, previous] : std::views::zip(state.weap_state, anims)) {
                            active.weap_anim = previous.weap_anim;
                        }
                    }
                }

                // Only the client's own choice of none is instant: on a ladder the engine changes to none by itself,
                // while the usercmd names the weapon, and that drop plays out.
                static void pm_begin_weapon_change_instant(bool& instant, const game::Pmove* const move) {
                    instant = instant or (player::is_local(*move->ps) and not weapon::armed(move->cmd.weapon));
                }

                static void pm_weapon_check_for_change_weapon_raise(
                    const auto next,
                    game::Pmove* const move,
                    auto,
                    auto,
                    auto,
                    auto,
                    const game::PlayerHandIndex hand
                ) {
                    const auto& state = *move->ps;

                    if (not handled<^^Settings::Handling::double_taps>(state, state.weap_common.weapon)) {
                        return next();
                    }

                    game::pm_weapon_idle(move, hand);
                    weapon::pm_start_weapon_anim(*move->ps, game::WeaponAnimNumber::force_idle, hand);
                }

                static void pm_weapon_finish_weapon_change(const auto next, game::Pmove* const move, auto...) {
                    auto& state = *move->ps;
                    const auto raised = move->cmd.weapon;
                    const auto slot = state.weapons_equipped | index_of(raised.data, &game::Weapon::data);

                    if (slot and handled<^^Settings::Handling::always_first_raise>(state, raised)) {
                        state.weap_equipped_data[*slot].used_before = false;
                    }

                    next();
                }

                static void pm_weapon_off_hand_prepare(const auto next, game::Pmove* const move) {
                    auto& state = *move->ps;
                    auto& common = state.weap_common;
                    const auto& active = weapon::active(state, game::PlayerHandIndex::right);
                    const auto before = active.weapon_state;

                    next();

                    if (active.weapon_state == before) {
                        return;
                    }

                    if (
                        not any_set<game::PlayerWeaponFlags::using_offhand_underbarrel>(common.weap_flags)
                        and handled<^^Settings::Handling::instaswaps>(state, common.weapon)
                    ) {
                        common.weapon = {};
                    }

                    if (not player::is_local(state)) {
                        return;
                    }

                    const auto& [equipment] = settings<Settings::EquipmentAnimations>();
                    const auto lethal = weapon::definition(common.off_hand).weap_def->offhand_class
                        == common.offhand_primary;
                    const auto animation = lethal ? equipment.primary_offhand : equipment.secondary_offhand;

                    if (not animation) {
                        return;
                    }

                    const auto used = std::to_underlying(common.last_weapon_hand) + 1;

                    for (const auto hand : weapon::hands | std::views::take(used)) {
                        weapon::pm_start_weapon_anim(state, *animation, hand);
                    }
                }

                static void start_weapon_anim(
                    const auto next,
                    const game::LocalClientNum client,
                    const game::Weapon weapon,
                    const game::PlayerHandIndex hand,
                    const WeapAnimFiles animation,
                    const WeapAnimFiles previous,
                    const float transition
                ) {
                    const auto raising = weapon::active(game::cg.get()->predicted_player_state, hand).weapon_state
                        == game::WeaponState::raising;
                    using enum WeapAnimFiles;
                    const auto raised = one_of(animation, raise, first_raise, quick_raise, empty_raise);
                    const auto shax = raised and raising
                        ? variant_value<^^Settings::Variant::shax>(*settings<Settings::Weapons>(), weapon)
                        : std::nullopt;
                    const auto loaded = [](const Settings::Cut& cut) {
                        return weapon::anim_parts(cut.animation) != nullptr;
                    };
                    blends[hand].reset();

                    if (not shax or not loaded(shax->cut) or not shax->prior.transform(loaded).value_or(true)) {
                        return next();
                    }

                    if (not shax->prior) {
                        return play_shax(client, weapon, hand, shax->cut, previous, transition);
                    }

                    next(client, weapon, hand, shax->prior->animation, previous, transition);

                    blends[hand] = Blend{
                        .weapon = weapon,
                        .shax = *shax,
                    };
                }

                static void weapon_run_x_model_anims(
                    const auto next,
                    const game::LocalClientNum client,
                    auto,
                    const game::PlayerHandIndex hand
                ) {
                    next();

                    auto& awaited = blends[hand];

                    if (not awaited) {
                        return;
                    }

                    auto& [weapon, shax, seen] = *awaited;
                    const auto& [animation, frame] = *shax.prior;
                    const int frames{weapon::anim_parts(animation)->numframes};
                    const auto tree = weapon::view_model_tree(hand);
                    const auto time = game::x_anim_get_time(tree, static_cast<std::uint32_t>(animation));
                    const auto looped = time < std::exchange(seen, time);
                    const auto reached = time * static_cast<float>(frames)
                        >= static_cast<float>(std::min(frame, frames));

                    if (reached or looped) {
                        play_shax(client, weapon, hand, shax.cut, animation, force_idle_transition);
                        awaited.reset();
                    }
                }
            };

            static void post_unpack() {
                std::ranges::for_each(game::action_slot_usage_allowed_weapon_state_checks, memory::skip);
            }
        };
    }

    bool weapon_handling::fires_aimed(const game::PlayerState& state) {
        return &state == &game::cg.get()->predicted_player_state
            and (game::cg_pmove.get()->cmd.buttons & melee_button) == 0u
            and std::ranges::any_of(state.weap_state, firing)
            and variant_value<^^Settings::Variant::ads_on_fire>(
                *settings<Settings::Weapons>(),
                state.weap_common.weapon
            );
    }

    gui::menu::Page weapon_handling::page(const game::Weapon weapon) {
        const auto name = weapon::variant(weapon);
        auto shax = preference<^^Settings::Variant::shax>(name);

        auto rows = reflect::map_fields<Settings::Handling>([&name]<std::meta::info Behaviour> {
            return gui::menu::Row{
                gui::menu::caption<Behaviour>(),
                gui::menu::Toggle{.state = preference<^^Settings::Variant::handling, Behaviour>(name)},
            };
        }) | std::ranges::to<std::vector>();

        rows.emplace_back(
            gui::menu::caption<^^Settings::Variant::ads_on_fire>(),
            gui::menu::Toggle{.state = preference<^^Settings::Variant::ads_on_fire>(name)}
        );
        rows.push_back(gui::menu::submenu("Mirror Animations", [weapon, name] {
            return mirror_rows(weapon, name);
        }));

        rows.append_range(
            cut_rows("Shax", "reload", gui::menu::adapted<std::optional<Settings::Cut>>(
                shax,
                [](const std::optional<Settings::Shax>& chosen) -> std::optional<Settings::Cut> {
                    return chosen.transform(&Settings::Shax::cut);
                },
                [](const std::optional<Settings::Shax>& chosen, const std::optional<Settings::Cut>& value) {
                    return value.transform([&chosen](const Settings::Cut& picked) {
                        return Settings::Shax{
                            .cut = picked,
                            .prior = chosen.and_then(&Settings::Shax::prior),
                        };
                    });
                }
            )) | std::views::as_rvalue
        );

        if (shax.get()) {
            rows.append_range(
                cut_rows("Shax Prior", "raise", gui::menu::adapted<std::optional<Settings::Cut>>(
                    std::move(shax),
                    [](const std::optional<Settings::Shax>& chosen) {
                        return chosen.and_then(&Settings::Shax::prior);
                    },
                    [](std::optional<Settings::Shax> chosen, const std::optional<Settings::Cut>& value) {
                        chosen->prior = value;

                        return chosen;
                    }
                )) | std::views::as_rvalue
            );
        }

        return {
            .title = weapon::caption(weapon),
            .rows = std::move(rows),
        };
    }
}
