#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "components/menu.hpp"
#include "core/bytes.hpp"
#include "core/guarded.hpp"
#include "core/ranges.hpp"
#include "core/vector.hpp"
#include "game/game.hpp"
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
        struct Target {
            std::size_t number;
            game::ScrString bone;
            Vector point;
        };

        struct Server {
            static constexpr auto tag_position = game::g_get_entity_world_tag_position;
            static constexpr auto state = &game::Gentity::s;
            static constexpr auto entity = player::entity;

            [[nodiscard]] static const game::Bgs& bgs() {
                return *game::level_bgs.get();
            }

            [[nodiscard]] static bool alive(const std::size_t number) {
                return player::connected(number) and player::alive(entity(number));
            }
        };

        struct Client {
            static constexpr auto tag_position = game::cg_get_entity_world_tag_position;
            static constexpr auto state = &game::Centity::next_state;

            [[nodiscard]] static const game::Bgs& bgs() {
                return game::cg.get()->bgs;
            }

            [[nodiscard]] static game::Centity& entity(const std::size_t number) {
                return game::cg_entities.get()[number];
            }

            [[nodiscard]] static bool alive(const std::size_t number) {
                const auto& current = entity(number);

                return any_set<game::CentityFlags::valid>(current.flags)
                    and (current.*state).e_type == game::EntityType::player
                    and not any_set<game::EntityStateFlags::dead>((current.*state).lerp.e_flags);
            }
        };

        constexpr auto lethal = 10000.0f;
        constexpr auto remembered = 64uz;
        constexpr auto local = game::LocalClientNum::client_0;

        struct Decision {
            std::int32_t time;
            std::optional<std::size_t> target;
            bool valid{};
        };

        struct Decisions {
            std::array<Decision, remembered> entries{};
            std::size_t next{};
        };

        Guarded<Decisions> decisions{};

        [[nodiscard]] std::optional<game::ScrString> bone(const game::DObj& object, const game::HitLocation location) {
            for (const auto index : std::views::iota(0, game::dobj_get_num_models(&object))) {
                const auto& model = *game::dobj_get_model(&object, index);
                const auto count = model.part_classification != nullptr ? std::size_t{model.num_bones} : 0uz;
                const auto part = std::span{model.part_classification, count} | index_of(std::to_underlying(location));

                if (part) {
                    return model.bone_names[*part];
                }
            }

            return std::nullopt;
        }

        template<typename S>
        [[nodiscard]] std::optional<Target> target(const std::size_t number, const game::HitLocation location) {
            const auto index = static_cast<std::int32_t>(number);
            const auto* const object = S::alive(number) ? S::bgs().get_d_obj(index, local) : nullptr;
            const auto name = object != nullptr ? bone(*object, location) : std::nullopt;
            Vector point{};

            if (not name or S::tag_position(local, index, *name, point.data()) == 0) {
                return std::nullopt;
            }

            return Target{
                .number = number,
                .bone = *name,
                .point = point,
            };
        }

        [[nodiscard]] float miss(
            const Settings::Aimbot& aimbot,
            const game::BulletFireParams& bullet,
            const game::BulletTraceResults& result,
            const Vector& point
        ) {
            return aimbot.mode == Settings::Aimbot::Mode::field_of_view
                ? degrees_between(std::to_array(bullet.dir), point - std::to_array(bullet.start))
                    / static_cast<float>(aimbot.fov)
                : length(point - std::to_array(result.hit_pos)) / static_cast<float>(aimbot.distance);
        }

        template<typename S>
        [[nodiscard]] std::optional<std::size_t> choose(
            const Settings::Aimbot& aimbot,
            const game::PlayerState& shooter,
            const game::BulletFireParams& bullet,
            const game::BulletTraceResults& result
        ) {
            const auto grounded = shooter.ground_entity_num != game::entity_none;
            const auto* const held = weapon::definition(shooter.weap_common.weapon).name;

            if ((grounded and aimbot.mid_air_only) or (aimbot.weapon and *aimbot.weapon != held)) {
                return std::nullopt;
            }

            const auto& characters = S::bgs().characterinfo;
            const auto self = static_cast<std::size_t>(shooter.client_num);
            const auto team = characters[self].team;
            std::pair<float, std::size_t> best{1.0f, game::max_clients};

            for (const auto number : std::views::iota(0uz, game::max_clients)) {
                const auto hostile = number != self and (team == game::Team::free or characters[number].team != team);
                const auto found = hostile ? target<S>(number, aimbot.hit_location) : std::nullopt;

                if (found) {
                    best = std::min(best, std::pair{miss(aimbot, bullet, result, found->point), number});
                }
            }

            return best.second < game::max_clients ? std::optional{best.second} : std::nullopt;
        }

        template<typename S>
        void strike(
            game::BulletFireParams& bullet,
            game::BulletTraceResults& result,
            const Target& target,
            const game::HitLocation location
        ) {
            const auto& [number, bone, point] = target;
            const auto start = std::to_array(bullet.start);
            const auto offset = point - start;
            const auto distance = length(offset);
            const auto direction = offset / distance;
            const auto range = std::max(length(std::to_array(bullet.end) - start), distance);
            const auto surface = (S::entity(number).*S::state).surf_type;
            const auto& [normal_x, normal_y, normal_z] = direction * -1.0f;
            const auto& [x, y, z] = point;

            std::ranges::copy(direction, bullet.dir);
            std::ranges::copy(start + direction * range, bullet.end);
            bullet.damage_multiplier = lethal;

            result = game::BulletTraceResults{
                .trace = {
                    .fraction = distance / range,
                    .normal = {normal_x, normal_y, normal_z},
                    .surface_flags = static_cast<game::SurfFlags>(surface << game::surface_type_shift),
                    .contents = game::Contents::body,
                    .hit_type = game::TraceHitType::entity,
                    .hit_id = static_cast<std::uint16_t>(number),
                    .model_index = 0,
                    .part_name = bone,
                    .part_group = static_cast<std::uint16_t>(location),
                    .allsolid = false,
                    .startsolid = false,
                    .walkable = false,
                    .get_penetration = false,
                    .remove_pitch_and_roll_rotations = false,
                },
                .hit_ent = &S::entity(number),
                .hit_pos = {x, y, z},
                .ignore_hit_ent = false,
                .depth_surface_type = surface,
                .hit_client_num = result.hit_client_num,
            };
        }

        template<typename S>
        [[nodiscard]] bool aimed(
            const game::PlayerState& shooter,
            const std::int32_t time,
            game::BulletFireParams& bullet,
            game::BulletTraceResults& result
        ) {
            const auto& [aimbot] = settings<Settings::Aimbot>();

            if (not aimbot.enabled or not std::ranges::equal(bullet.start, bullet.orig_start)) {
                return false;
            }

            const auto lookup_decision = [time](const Decisions& known) -> std::optional<std::optional<std::size_t>> {
                for (const auto& entry : known.entries) {
                    if (entry.valid and entry.time == time) {
                        return entry.target;
                    }
                }

                return std::nullopt;
            };

            auto number = decisions.with(lookup_decision);

            if (not number) {
                const auto picked = choose<S>(aimbot, shooter, bullet, result);

                number = decisions.with([&](Decisions& known) {
                    if (const auto existing = lookup_decision(known)) {
                        return *existing;
                    }

                    known.entries[known.next] = {
                        .time = time,
                        .target = picked,
                        .valid = true,
                    };
                    known.next = (known.next + 1uz) % known.entries.size();

                    return picked;
                });
            }

            const auto found = number->and_then([&aimbot](const std::size_t picked) {
                return target<S>(picked, aimbot.hit_location);
            });

            if (found) {
                strike<S>(bullet, result, *found, aimbot.hit_location);
            }

            return found.has_value();
        }

        void pick() {
            const auto held = weapon::held();

            if (not held) {
                return menu::toast(weapon::missing);
            }

            const std::string_view name{weapon::definition(*held).name};

            edit_settings([name](Settings::Aimbot& aimbot) {
                aimbot.weapon = aimbot.weapon == name ? std::nullopt : std::optional<std::string>{name};
            });
        }

        [[nodiscard]] std::string chosen_weapon() {
            const auto& [aimbot] = settings<Settings::Aimbot>();

            return aimbot.weapon
                ? weapon::registered(*aimbot.weapon).transform(weapon::caption).value_or(*aimbot.weapon)
                : "Any";
        }

        struct Aimbot : Component<Aimbot> {
            struct Hooks {
                static bool bullet_trace(
                    const auto next,
                    game::BulletFireParams* const bullet,
                    auto,
                    auto,
                    game::Gentity* const attacker,
                    game::BulletTraceResults* const result,
                    auto
                ) {
                    const auto hit = next();
                    const auto* const client = attacker->client;
                    const auto own = player::number(*attacker) == player::local();

                    return (own and aimed<Server>(client->ps, client->last_server_time, *bullet, *result)) or hit;
                }

                static bool cg_bullet_trace(
                    const auto next,
                    auto,
                    game::BulletFireParams* const bullet,
                    auto,
                    const game::Centity* const attacker,
                    game::BulletTraceResults* const result,
                    auto
                ) {
                    const auto hit = next();
                    const auto& state = game::cg.get()->predicted_player_state;
                    const auto own = attacker->next_state.number == state.client_num;

                    return (own and aimed<Client>(state, state.command_time, *bullet, *result)) or hit;
                }
            };

            struct Menu {
                static std::vector<gui::menu::Row> aimbot() {
                    auto rows = setting_rows<Settings::Aimbot>();

                    rows.emplace_back(
                        "Weapon",
                        gui::menu::Readout{
                            .shown = chosen_weapon,
                            .action = {pick},
                        }
                    );

                    return rows;
                }
            };
        };
    }
}
