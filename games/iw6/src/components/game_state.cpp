#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <iterator>
#include <meta>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "components/game_state.hpp"
#include "components/menu.hpp"
#include "core/bytes.hpp"
#include "core/reflect.hpp"
#include "game/game.hpp"
#include "game/gsc.hpp"
#include "game/level.hpp"
#include "game/player.hpp"
#include "game/structs/assets.hpp"
#include "game/structs/server.hpp"
#include "game/structs/shared.hpp"
#include "game/weapon.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        constexpr std::string_view weapon_prefix{"weapon_"};
        constexpr std::uint8_t quiet_impact{0xFF};
        constexpr auto world_part_bits = 4u;
        constexpr auto world_state_bits = 3u;

        std::atomic<std::optional<std::int32_t>> world_resync{};
        std::optional<Settings::ScriptState> recording{};

        [[nodiscard]] std::span<game::GGlassPiece> glass_pieces() {
            const auto& data = **game::g_glass_data.get();

            return {data.glass_pieces, data.piece_count};
        }

        [[nodiscard]] std::vector<Settings::Pane> shattered() {
            std::vector<Settings::Pane> panes{};

            for (const auto& [index, piece] : glass_pieces() | std::views::enumerate) {
                if (piece.damage_taken != 0u) {
                    panes.push_back({
                        .piece = static_cast<std::uint16_t>(index),
                        .damage = piece.damage_taken,
                    });
                }
            }

            return panes;
        }

        void restore_glass(const std::vector<Settings::Pane>& panes) {
            const auto pieces = glass_pieces();

            std::ranges::fill(
                pieces,
                game::GGlassPiece{
                    .damage_taken = 0u,
                    .collapse_time = 0u,
                    .last_state_change_time = game::level.get()->time,
                    .impact_dir = quiet_impact,
                    .impact_pos = {},
                }
            );

            for (const auto& [piece, damage] : panes) {
                pieces[piece].damage_taken = damage;
            }
        }

        void resync_glass() {
            game::cg_glass_shutdown();
            game::cg_glass_init(true);

            for (const auto piece : std::views::iota(0u, static_cast<std::uint32_t>(glass_pieces().size()))) {
                game::cg_glass_changes.get()[piece] = {
                    .state = game::g_glass_get_piece_state(piece),
                    .impact_dir = quiet_impact,
                    .impact_pos = {},
                };
            }
        }

        [[nodiscard]] std::ranges::view auto destructibles(const std::uint32_t first, const std::uint32_t last) {
            return std::views::iota(first, last) | std::views::filter([](const std::uint32_t index) {
                const auto& def = *game::cm.get()->scriptable_map_ents.instances[index].def;

                return std::ranges::any_of(std::span{def.parts, def.part_count}, [](const auto& part) {
                    return part.states->max_health != 0u;
                });
            });
        }

        [[nodiscard]] std::vector<Settings::Scriptable> broken() {
            const auto& ents = game::cm.get()->scriptable_map_ents;
            std::vector<Settings::Scriptable> parts{};

            for (const auto instance : destructibles(0u, ents.instance_count)) {
                const auto& def = *ents.instances[instance].def;

                for (const auto part : std::views::iota(0u, std::uint32_t{def.part_count})) {
                    const auto* const holder = instance < ents.replicated_instance_count
                            and part < def.server_instance_part_count
                        ? ents.instances
                        : *game::scriptable_cl_instances.get();
                    const auto& [health, executed, state] = holder[instance].part_states[part];

                    if (state != 0u or health != def.parts[part].states->max_health) {
                        parts.push_back({
                            .instance = static_cast<std::uint16_t>(instance),
                            .part = static_cast<std::uint16_t>(part),
                            .state = state,
                            .health = health,
                        });
                    }
                }
            }

            return parts;
        }

        [[nodiscard]] game::ScriptableInstancePartState wanted(
            const std::vector<Settings::Scriptable>& saved,
            const game::ScriptableInstance& instance,
            const std::uint32_t index,
            const std::uint32_t part
        ) {
            const auto found = std::ranges::find_if(saved, [index, part](const Settings::Scriptable& entry) {
                return entry.instance == index and entry.part == part;
            });
            const auto intact = found == saved.end();
            const auto state = intact ? std::uint8_t{} : static_cast<std::uint8_t>(found->state);

            return {
                .cur_health = intact ? instance.def->parts[part].states->max_health : found->health,
                .last_executed_state_index = state,
                .state_index = state,
            };
        }

        void publish(const std::uint32_t slot, const std::uint32_t state) {
            const auto position = slot * world_part_bits;
            auto& word = game::scriptable_sv_world.get()->data[position / 32u];

            word = with_bits(
                word,
                {
                    .shift = position % 32u,
                    .width = world_state_bits,
                },
                state
            );
        }

        void restore_scriptables(const std::vector<Settings::Scriptable>& saved) {
            const auto& ents = game::cm.get()->scriptable_map_ents;
            const auto& slots = game::scriptable_sv_world_map.get()->indices;

            for (const auto index : destructibles(ents.reserved_instance_count, ents.replicated_instance_count)) {
                auto& instance = ents.instances[index];
                const std::uint32_t parts{instance.def->server_instance_part_count};

                game::ScriptableEventParams params{
                    .context = game::ScriptableContext::server,
                    .callbacks = game::scriptable_sv_callbacks.get(),
                    .instance = &instance,
                    .damage_event = nullptr,
                    .scriptable_index = index,
                    .part_index = 0u,
                    .object_index = instance.linked_object,
                };

                for (const auto part : std::views::iota(0u, parts)) {
                    const auto target = wanted(saved, instance, index, part);
                    params.part_index = part;

                    if (instance.part_states[part].state_index != target.state_index) {
                        game::scriptable_sv_shutdown_active_events(&params);
                    }

                    instance.part_states[part] = target;

                    if (any_set<game::ScriptablePartFlags::replicated>(instance.def->parts[part].flags)) {
                        publish(slots[index] + part, target.state_index);
                    }
                }

                if (game::scriptable_bg_update_current_model(&instance) != 0) {
                    game::scriptable_sv_update_model_and_collision(index, instance.linked_object);
                }

                for (const auto part : std::views::iota(0u, parts) | std::views::drop(1)) {
                    params.part_index = part;
                    game::scriptable_sv_update_part_visibility(&params);
                }
            }
        }

        void resync_scriptables(
            const game::LocalClientNum client,
            const std::vector<Settings::Scriptable>& saved
        ) {
            for (const auto index : destructibles(0u, game::cm.get()->scriptable_map_ents.instance_count)) {
                auto& instance = (*game::scriptable_cl_instances.get())[index];

                for (const auto part : std::views::iota(0u, std::uint32_t{instance.def->part_count})) {
                    if (not any_set<game::ScriptablePartFlags::replicated>(instance.def->parts[part].flags)) {
                        instance.part_states[part] = wanted(saved, instance, index, part);
                    }
                }

                game::scriptable_bg_update_current_model(&instance);
                instance.flags = with_flags<game::ScriptableInstanceFlags::model_changed>(instance.flags);

                if (instance.linked_object >= game::max_entities) {
                    game::scriptable_cl_add_instance_to_update_list(client, index);
                }
            }
        }

        [[nodiscard]] std::string_view classname(const game::Gentity& entity) {
            return game::sl_convert_to_string(entity.classname);
        }

        [[nodiscard]] std::vector<Settings::Pickup> pickups() {
            return std::span{game::g_entities.get(), game::max_entities}
                | std::views::filter([](const game::Gentity& entity) {
                    return entity.r.is_in_use != 0u
                        and entity.s.e_type == game::EntityType::item
                        and not any_set<game::EntityStateFlags::no_draw>(entity.s.lerp.e_flags)
                        and classname(entity).starts_with(weapon_prefix);
                })
                | std::views::transform([](const game::Gentity& entity) {
                    return Settings::Pickup{
                        .weapon = std::string{classname(entity).substr(weapon_prefix.size())},
                        .location = {
                            .origin = std::to_array(entity.r.current_origin),
                            .angles = std::to_array(entity.r.current_angles),
                        },
                        .ammo = std::apply(
                            [](const auto&... items) {
                                return std::array{Settings::Ammo{
                                    .clip = items.clip_ammo_count[0],
                                    .left_clip = items.clip_ammo_count[1],
                                    .stock = items.ammo_count,
                                }...};
                            },
                            std::to_array(entity.item)
                        ),
                    };
                })
                | std::ranges::to<std::vector>();
        }

        template<std::meta::info Member>
        void record() {
            using Slot = [: std::meta::type_of(Member) :];

            auto& slot = recording.value().[: Member :];
            auto parameter = 0u;

            if constexpr (reflect::SpecializationOf<Slot, ^^std::vector>) {
                slot.push_back(gsc::take<typename Slot::value_type>(parameter));
            } else {
                slot = gsc::take<gui::menu::Unwrapped<Slot>>(parameter);
            }
        }

        struct GameState : Component<GameState> {
            struct Hooks {
                static void cg_glass_apply_changes(const auto next, const game::LocalClientNum client) {
                    auto due = world_resync.load(std::memory_order::acquire);

                    if (due and game::cl.get()->snap.server_time >= *due
                        and world_resync.compare_exchange_strong(due, std::nullopt)) {
                        resync_glass();

                        if (const auto state = saved_on_map(&Settings::Map::state)) {
                            resync_scriptables(client, state->engine.scriptables);
                        }
                    }

                    next();
                }
            };

            struct Builtins {
                static void restore_active_weapon(game::Gentity& self) {
                    const auto state = saved_on_map(&Settings::Map::state);

                    if (not state or not state->engine.active_weapon) {
                        return;
                    }

                    const auto& [hands, flags, selected] = *state->engine.active_weapon;
                    auto& ps = self.client->ps;

                    std::ranges::copy(hands, std::begin(ps.weap_state));
                    ps.weap_common.weap_flags = game::PlayerWeaponFlags{flags};

                    if (const auto weapon = game::g_get_weapon_for_name(selected.c_str());
                        weapon::name(weapon) == selected) {
                        game::g_select_weapon(ps.client_num, weapon);
                    }
                }
            };

            static void post_unpack() {
                reflect::for_each_field<Settings::ScriptState>([]<std::meta::info Member> {
                    gsc::add<&record<Member>>(
                        std::define_static_string("record_" + std::string{std::meta::identifier_of(Member)})
                    );
                });
            }
        };
    }

    void game_state::save(game::Gentity& player) {
        if (not player::alive(player)) {
            return menu::toast("Not Alive");
        }

        recording.emplace();
        gsc::call(player, "game_state::save_state");

        save_on_map([&player](Settings::Map& map) {
            map.state = Settings::GameState{
                .script = *std::exchange(recording, std::nullopt),
                .engine = {
                    .active_weapon = Settings::ActiveWeapon{
                        .hands = std::to_array(player.client->ps.weap_state),
                        .flags = std::to_underlying(player.client->ps.weap_common.weap_flags),
                        .selected = weapon::name(game::cl.get()->cgame_user_cmd_weapon),
                    },
                    .pickups = pickups(),
                    .glass = shattered(),
                    .scriptables = broken(),
                },
            };
        });

        menu::toast("Game State Saved");
    }

    void game_state::load(game::Gentity& player) {
        const auto state = saved_on_map(&Settings::Map::state);

        if (not state) {
            return menu::toast("No Game State");
        }

        if (not player::alive(player)) {
            return menu::toast("Not Alive");
        }

        const auto& [script, engine] = *state;

        restore_glass(engine.glass);
        restore_scriptables(engine.scriptables);
        world_resync = game::level.get()->time;
        gsc::call(player, "game_state::load_state", script, engine.pickups);
        menu::toast("Game State Loaded");
    }

    std::vector<gui::menu::Row> game_state::rows() {
        std::vector<gui::menu::Row> rows{};
        rows.emplace_back("Save", gui::menu::Action{.run = player::ordered(player::local(), save)});
        rows.emplace_back("Load", gui::menu::Action{.run = player::ordered(player::local(), load)});
        rows.append_range(setting_rows<Settings::GameStateOptions>() | std::views::as_rvalue);

        return rows;
    }
}
