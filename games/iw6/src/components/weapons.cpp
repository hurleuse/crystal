#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <deque>
#include <functional>
#include <iterator>
#include <limits>
#include <meta>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "components/binds.hpp"
#include "components/menu.hpp"
#include "components/weapon_editor.hpp"
#include "components/weapon_handling.hpp"
#include "core/bytes.hpp"
#include "core/ranges.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "core/vector.hpp"
#include "game/game.hpp"
#include "game/gsc.hpp"
#include "game/localize.hpp"
#include "game/player.hpp"
#include "game/structs/assets.hpp"
#include "game/structs/client.hpp"
#include "game/structs/server.hpp"
#include "game/structs/shared.hpp"
#include "game/weapon.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        using Option = gui::menu::Option<std::uint32_t>;

        enum class Fate {
            keep,
            take,
            drop,
        };

        struct Draft {
            game::Weapon weapon;
            std::optional<Settings::Ammo> ammo;
        };

        auto glitched = false;
        std::optional<std::pair<game::Weapon, bool>> latest_alt_animations{};
        std::deque<std::pair<std::string, Draft>> drafts{};

        void request(
            const Fate fate,
            const std::optional<game::Weapon> given = std::nullopt,
            const std::optional<Settings::Ammo> ammo = std::nullopt
        ) {
            player::call(player::local(), "weapons::request_weapon", fate, given.transform(weapon::name), ammo);
        }

        // BG_BuildWeaponAnimArrays builds the left hand's anims of an akimbo weapon when the last weapon hand is left.
        [[nodiscard]] std::pair<game::Weapon, bool> alt_source(const game::Weapon weapon) {
            const auto& common = game::cg.get()->predicted_player_state.weap_common;

            return {weapon, common.last_weapon_hand == game::PlayerHandIndex::left};
        }

        [[nodiscard]] gui::menu::Bound<game::Weapon> wielded(const game::Weapon base) {
            const auto current = [base] {
                const auto held = weapon::held();

                return held and held->fields.weapon_idx == base.fields.weapon_idx ? held : std::nullopt;
            };

            return {
                .get = [base, current] {
                    return current().value_or(base);
                },
                .set = [current](const game::Weapon edited) {
                    if (current()) {
                        request(Fate::take, edited);
                    }
                },
            };
        }

        template<typename T>
        [[nodiscard]] gui::menu::Bound<T> field(gui::menu::Bound<game::Weapon> weapon, const BitField bits) {
            return gui::menu::adapted<T>(
                std::move(weapon),
                [bits](const game::Weapon edited) {
                    return static_cast<T>(bits_at(edited.data, bits));
                },
                [bits](const game::Weapon edited, const T value) {
                    return game::Weapon{.data = with_bits(edited.data, bits, std::uint32_t{value})};
                }
            );
        }

        [[nodiscard]] std::vector<Option> camo_options(const game::WeaponCompleteDef& weapon) {
            const auto& table = string_table::find(weapon::camo_table.table);
            std::vector<Option> options{};
            options.push_back({
                .value = 0u,
                .label = std::string{gui::menu::none_label},
            });

            for (const auto row : string_table::rows(table)) {
                const auto* const name = string_table::cell(table, row, weapon::camo_name_column);
                const auto number = from_decimal<std::uint32_t>(
                    string_table::cell(table, row, weapon::camo_number_column)
                );

                if (number.value_or(0u) > 0u and weapon::accepts_camo(*weapon.weap_def, *number)) {
                    options.push_back({
                        .value = *number,
                        .label = localize::label(name),
                    });
                }
            }

            return options;
        }

        [[nodiscard]] std::vector<gui::menu::Row> choice_rows(
            const std::string_view title,
            std::vector<Option> options,
            gui::menu::Bound<std::uint32_t> value
        ) {
            if (options.size() == 1uz) {
                return {};
            }

            std::vector<gui::menu::Row> rows{};
            rows.emplace_back(std::string{title}, gui::menu::choice(std::move(value), std::move(options)));

            return rows;
        }

        [[nodiscard]] std::vector<gui::menu::Row> attachment_rows(
            const game::Weapon base,
            const gui::menu::Bound<game::Weapon>& weapon
        ) {
            std::vector<gui::menu::Row> rows{};

            for (const auto& slot : weapon::slots) {
                const auto list = weapon::listed(weapon::definition(base), slot);
                std::vector<Option> options{};
                options.push_back({
                    .value = 0u,
                    .label = std::string{gui::menu::none_label},
                });

                for (const auto& [number, attachment] : std::views::zip(std::views::iota(1u), list)) {
                    if (attachment != nullptr) {
                        options.push_back({
                            .value = number,
                            .label = localize::label(attachment->sz_display_name),
                        });
                    }
                }

                if (slot.title) {
                    rows.append_range(
                        choice_rows(*slot.title, std::move(options), field<std::uint32_t>(weapon, slot.bits))
                            | std::views::as_rvalue
                    );
                } else {
                    for (auto& [number, label] : options | std::views::drop(1)) {
                        const BitField bit{
                            .shift = slot.bits.shift + number - 1u,
                            .width = 1uz,
                        };
                        rows.emplace_back(std::move(label), gui::menu::Toggle{.state = field<bool>(weapon, bit)});
                    }
                }
            }

            return rows;
        }

        // Built when opened, so the clip size and the left clip follow the attachments picked on the weapon page. A
        // zero-width range would leave the slider's fill undefined, and riot shields hold no ammo. Without a player
        // state, BG_GetClipSize leaves out the rounds a perk adds per weapon class.
        [[nodiscard]] std::vector<gui::menu::Row> ammo_rows(Draft& draft) {
            const auto clip = game::bg_get_clip_size(nullptr, draft.weapon, false);
            const Settings::Ammo start{
                .clip = clip,
                .left_clip = clip,
                .stock = game::bg_start_ammo(draft.weapon, false),
            };
            const auto slider = [&draft, start](
                std::string label,
                std::int32_t Settings::Ammo::* const count,
                const std::int32_t most
            ) {
                gui::menu::Bound<float> value{
                    .get = [&draft, start, count] {
                        return static_cast<float>(draft.ammo.value_or(start).*count);
                    },
                    .set = [&draft, start, count](const float chosen) {
                        draft.ammo = draft.ammo.value_or(start);
                        *draft.ammo.*count = static_cast<std::int32_t>(std::lround(chosen));
                    },
                };
                const gui::menu::Range range{
                    .min = 0.0f,
                    .max = static_cast<float>(std::max(most, 1)),
                    .step = 1.0f,
                };

                return gui::menu::Row{
                    std::move(label),
                    gui::menu::Slider{
                        .value = std::move(value),
                        .range = range,
                    },
                };
            };
            std::vector<gui::menu::Row> rows{};
            rows.push_back(slider("Clip", &Settings::Ammo::clip, clip));

            if (game::bg_weapon_is_dual_wield(draft.weapon)) {
                rows.push_back(slider("Left Clip", &Settings::Ammo::left_clip, clip));
            }

            rows.push_back(slider("Stock", &Settings::Ammo::stock, game::bg_max_ammo(draft.weapon, false)));
            rows.push_back(gui::menu::marked("Default", gui::menu::bound(draft.ammo), std::optional<Settings::Ammo>{}));

            return rows;
        }

        [[nodiscard]] gui::menu::Page weapon_page(const game::Weapon base) {
            const auto& def = weapon::definition(base);
            auto found = std::ranges::find(drafts, def.name, &std::pair<std::string, Draft>::first);

            if (found == drafts.end()) {
                drafts.emplace_back(
                    def.name,
                    Draft{
                        .weapon = base,
                        .ammo = {},
                    }
                );
                found = std::prev(drafts.end());
            }

            auto& draft = found->second;
            draft.weapon.fields.weapon_idx = base.fields.weapon_idx;

            const auto weapon = gui::menu::bound(draft.weapon);
            auto rows = attachment_rows(base, weapon);

            rows.append_range(
                choice_rows("Camo", camo_options(def), field<std::uint32_t>(weapon, weapon::camo_bits))
                    | std::views::as_rvalue
            );

            rows.push_back(gui::menu::submenu("Ammo", [&draft] {
                return ammo_rows(draft);
            }));

            rows.emplace_back("Give", gui::menu::Action{.run = [&draft] {
                request(Fate::keep, draft.weapon, draft.ammo);
            }});

            rows.push_back(gui::menu::marked(
                "Pickup",
                [&draft] {
                    const auto& [weapons] = settings<Settings::Weapons>();
                    const auto& pickup = weapons.pickup;

                    return pickup and pickup->weapon == weapon::name(draft.weapon) and pickup->ammo == draft.ammo;
                },
                [&draft] {
                    edit_settings([&draft](Settings::Weapons& weapons) {
                        weapons.pickup = Settings::Loaded{
                            .weapon = weapon::name(draft.weapon),
                            .ammo = draft.ammo,
                        };
                    });
                }
            ));

            return {
                .title = weapon::caption(base),
                .rows = std::move(rows),
            };
        }

        [[nodiscard]] gui::menu::Page attachments_page(const game::Weapon current) {
            return {
                .title = weapon::caption(current),
                .rows = attachment_rows(current, wielded(current)),
            };
        }

        [[nodiscard]] gui::menu::Page camo_page(const game::Weapon current) {
            const auto camo = field<std::uint32_t>(wielded(current), weapon::camo_bits);

            return {
                .title = weapon::caption(current),
                .rows = gui::menu::marked(camo, camo_options(weapon::definition(current))),
            };
        }

        [[nodiscard]] std::vector<gui::menu::Row> category_rows(const weapon::Category& category) {
            std::vector<gui::menu::Row> rows{};

            for (const auto& listing : weapon::listings(category)) {
                const auto found = weapon::from_reference(listing.reference);
                auto name = found.transform(weapon::caption);

                if (name and not std::ranges::contains(rows, *name, &gui::menu::Row::label)) {
                    auto find = std::bind_front(weapon::registered, std::string{weapon::definition(*found).name});

                    rows.push_back(gui::menu::submenu(std::move(*name), std::move(find), weapon_page, weapon::missing));
                }
            }

            return rows;
        }

        [[nodiscard]] std::vector<gui::menu::Row> list_rows() {
            return weapon::categories
                | std::views::transform([](const weapon::Category& category) {
                    return gui::menu::submenu(localize::label(category.caption), [&category] {
                        return category_rows(category);
                    });
                })
                | std::ranges::to<std::vector>();
        }

        [[nodiscard]] std::vector<gui::menu::Row> glitch_rows() {
            return reflect::map_fields<Settings::AltGlitch>([]<std::meta::info Member> -> gui::menu::Row {
                using Value = [: std::meta::type_of(Member) :];

                auto stored = gui::menu::bound<Value>(stored_settings(), [](auto& root) -> auto& {
                    return root.weapons.alt_glitch.[: Member :];
                });
                gui::menu::Bound<Value> value{
                    .get = std::move(stored.get),
                    .set = [set = std::move(stored.set)](Value chosen) {
                        set(std::move(chosen));
                        weapon::rebuild_view_model();
                    },
                };

                if constexpr (std::same_as<Value, bool>) {
                    return {gui::menu::caption<Member>(), gui::menu::Toggle{.state = std::move(value)}};
                } else {
                    return {
                        gui::menu::caption<Member>(),
                        gui::menu::Readout{
                            .shown = [get = std::move(value.get)] {
                                return get().value_or(std::string{gui::menu::none_label});
                            },
                            .action = {.run = [set = std::move(value.set)] {
                                const auto held = weapon::held();
                                held ? set(weapon::variant(*held)) : menu::toast(weapon::missing);
                            }},
                        },
                    };
                }
            }) | std::ranges::to<std::vector>();
        }

        struct Weapons : Component<Weapons> {
            struct Hooks {
                static float bg_get_surface_penetration_depth(const auto next) {
                    return settings<Settings::Game::Patches>()->wallbang_everything
                        ? std::numeric_limits<float>::max()
                        : next();
                }

                static void cg_create_weapon_view_model_x_anim_defs(
                    const auto next,
                    auto,
                    const game::Weapon weapon,
                    game::ClientPlayerWeaponInfo* const info
                ) {
                    next();

                    const auto& [glitch] = settings<Settings::AltGlitch>();

                    if (not glitched or not glitch.weapon) {
                        return;
                    }

                    std::array<char, 1024uz> buffer{};

                    if (*glitch.weapon != weapon::variant_into(weapon, buffer)) {
                        return;
                    }

                    const auto source = glitch.dynamic
                        ? latest_alt_animations
                        : glitch.animations.and_then(weapon::parsed).transform(alt_source);

                    if (source) {
                        const auto& [built, left] = *source;
                        game::PlayerWeaponAnimArrays arrays{};
                        game::bg_build_weapon_anim_arrays(built, left, arrays.normal_anim_array, arrays.alt_anim_array);
                        game::cg_create_weapon_view_model_x_anim(arrays.alt_anim_array, &info->anims_two_handed);
                    }
                }

                // The engine refills the alt mode set only for some weapons; the stock glitch shows whichever did
                // last, with the hand it was built for.
                static void cg_create_weapon_view_model_x_anim_defs_alt_mode(const game::Weapon weapon) {
                    const auto& [glitch] = settings<Settings::AltGlitch>();

                    if (glitch.weapon) {
                        std::array<char, 1024uz> buffer{};

                        if (*glitch.weapon == weapon::variant_into(weapon, buffer)) {
                            return;
                        }
                    }

                    latest_alt_animations = alt_source(weapon);
                }
            };

            struct Builtins {
                static bool registered_weapon(const std::string_view name) {
                    const auto weapon = weapon::parsed(std::string{name});

                    return weapon and weapon::name(*weapon) == name;
                }

                static game::Gentity& fire_grenade(
                    game::Gentity& self,
                    const std::string_view name,
                    const Vector origin,
                    const Vector velocity
                ) {
                    const auto weapon = weapon::registered(std::string{name}).value();
                    constexpr auto rotate = 1;
                    const auto fuse = weapon::definition(weapon).weap_def->state_timers.fuse_time;

                    return *game::g_fire_grenade(&self, origin.data(), velocity.data(), weapon, rotate, fuse);
                }

                static void stop_drawing(game::Gentity& self) {
                    self.s.lerp.e_flags = with_flags<game::EntityStateFlags::no_draw>(self.s.lerp.e_flags);
                }
            };

            struct Binds {
                static void vish_glitch() {
                    game::cg_select_weapon(game::LocalClientNum::client_0, game::Weapon{}, 0);
                }

                static void grab_knife() {
                    player::call(player::local(), "weapons::grab_knife");
                }

                static void illusion() {
                    player::order(player::local(), [](game::Gentity& player) {
                        for (auto& state : player.client->ps.weap_state) {
                            state.weapon_state = game::WeaponState::ready;
                        }
                    });
                }

                static void illusion_reset() {
                    player::order(player::local(), [](game::Gentity& player) {
                        std::ranges::for_each(player.client->ps.weap_state, weapon::make_ready);
                    });
                }

                static void mala() {
                    player::order(player::local(), [](game::Gentity& player) {
                        auto& flags = player.client->ps.weap_common.weap_flags;
                        flags = with_flags<game::PlayerWeaponFlags::using_offhand>(flags);
                    });
                }

                static void rechamber_jitter() {
                    player::order(player::local(), [](game::Gentity& player) {
                        auto& state = player.client->ps;
                        auto& common = state.weap_common;
                        const auto slot = state.weapons_equipped | index_of(common.weapon.data, &game::Weapon::data);

                        if (
                            not player::alive(player)
                            or not weapon::armed(common.weapon)
                            or not slot
                            or any_set<game::PlayerWeaponFlags::using_offhand>(common.weap_flags)
                        ) {
                            return;
                        }

                        auto& equipped = state.weap_equipped_data[*slot];
                        auto& right = weapon::active(state, game::PlayerHandIndex::right);

                        if (equipped.dual_wielding) {
                            return;
                        }

                        if (common.last_weapon_hand == game::PlayerHandIndex::left) {
                            common.last_weapon_hand = game::PlayerHandIndex::right;
                            equipped.needs_rechamber[0] = false;

                            if (one_of(right.weapon_state, game::WeaponState::firing, game::WeaponState::rechambering)) {
                                weapon::make_ready(right);
                                weapon::pm_start_weapon_anim(
                                    state,
                                    game::WeaponAnimNumber::force_idle,
                                    game::PlayerHandIndex::right
                                );
                            }

                            return;
                        }

                        const auto alternate = any_set<game::PlayerWeaponFlags::alternate>(common.weap_flags);

                        if (not game::bg_is_bolt_action(common.weapon, alternate)) {
                            return menu::toast("Not Bolt Action");
                        }

                        std::int32_t fire_time{};
                        std::int32_t fire_delay{};
                        game::bg_get_fire_time(&state, common.weapon, alternate, true, &fire_time, &fire_delay);

                        if (fire_time <= 0 or fire_delay <= 0 or fire_time != fire_delay) {
                            return menu::toast("Cannot Rechamber Jitter");
                        }

                        if (
                            game::bg_get_ammo_in_clip_for_weapon(
                                &state,
                                common.weapon,
                                alternate,
                                game::PlayerHandIndex::right
                            ) <= 0
                        ) {
                            return menu::toast("Clip Empty");
                        }

                        common.last_weapon_hand = game::PlayerHandIndex::left;
                        equipped.needs_rechamber[0] = true;
                        right.weapon_state = game::WeaponState::firing;
                        right.weapon_time = 1;
                        right.weapon_delay = 1;
                    });
                }

                [[=binds::Options{glitch_rows}]] static void alt_glitch() {
                    glitched = not glitched;
                    weapon::rebuild_view_model();
                }

                static void weapon_pickup() {
                    const auto& [weapons] = settings<Settings::Weapons>();

                    if (not weapons.pickup) {
                        return menu::toast("No Pickup Weapon");
                    }

                    const auto& [chosen, ammo] = *weapons.pickup;
                    player::call(player::local(), "weapons::weapon_pickup", chosen, ammo);
                }
            };

            struct Menu {
                static std::vector<gui::menu::Row> weapons() {
                    std::vector<gui::menu::Row> rows{};
                    rows.reserve(9uz);
                    rows.emplace_back("Take Weapon", gui::menu::Action{.run = [] {
                        request(Fate::take);
                    }});
                    rows.emplace_back("Drop Weapon", gui::menu::Action{.run = [] {
                        request(Fate::drop);
                    }});
                    rows.push_back(gui::menu::submenu("Weapon List", list_rows));
                    rows.push_back(gui::menu::submenu("Attachments", weapon::held, attachments_page, weapon::missing));
                    rows.push_back(gui::menu::submenu("Camo", weapon::held, camo_page, weapon::missing));
                    rows.push_back(
                        gui::menu::submenu("Settings", weapon::held, weapon_handling::page, weapon::missing)
                    );
                    rows.push_back(setting_row<^^Settings::Weapons::all>());
                    rows.push_back(setting_row<^^Settings::Weapons::equipment_animations>());
                    rows.push_back(gui::menu::submenu("Weapon Editor", weapon_editor::rows));

                    return rows;
                }
            };
        };
    }
}
