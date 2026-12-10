#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <span>
#include <string_view>

#include "core/cstring_view.hpp"
#include "core/text.hpp"
#include "game/game.hpp"
#include "game/structs/server.hpp"
#include "game/structs/shared.hpp"
#include "memory/hook.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        constexpr auto tagged_capacity = 128uz;

        thread_local std::array<char, tagged_capacity> message_name{};

        [[nodiscard]] bool custom(const std::int32_t controller) {
            const auto style = memory::original<game::gamer_profile_get_using_elite_clan_tag>(controller);

            return style == game::ClanTagStyle::none and *game::gamer_profile_get_clan_name(controller) != '\0';
        }

        [[nodiscard]] CStringView tagged_into(
            const auto& holder,
            const std::string_view name,
            std::array<char, tagged_capacity>& buffer,
            const char reset = '7'
        ) {
            const std::string_view text{holder.elite_clan_tag_text};
            const auto style = static_cast<game::ClanTagStyle>(holder.use_elite_clan_tag);

            if (text.empty() or style == game::ClanTagStyle::none) {
                return copy_terminated(buffer, name);
            }

            constexpr auto limit = static_cast<std::ptrdiff_t>(tagged_capacity - 1uz);
            char* const end = style == game::ClanTagStyle::plain
                ? std::format_to_n(buffer.data(), limit, "[{}]{}", text, name).out
                : std::format_to_n(
                    buffer.data(),
                    limit,
                    "[^{}{}^{}]{}",
                    style == game::ClanTagStyle::yellow ? '3' : '1',
                    text,
                    reset,
                    name
                ).out;
            *end = '\0';

            return *CStringView::from_terminated(
                std::span{buffer}.first(static_cast<std::size_t>(end - buffer.data()) + 1uz)
            );
        }

        [[nodiscard]] std::int32_t retagged(
            const std::int32_t found,
            const game::LocalClientNum local,
            const std::int32_t client,
            const char reset,
            const std::span<char> field,
            const char* const name
        ) {
            if (found != 0 and game::cl_local_client_is_in_game(local) != 0) {
                const auto& holder = game::cg.get()->bgs.clientinfo[client];
                std::array<char, tagged_capacity> buffer{};
                copy_terminated(field, tagged_into(holder, name, buffer, reset));
            }

            return found;
        }

        struct ClanTags : Component<ClanTags> {
            struct Hooks {
                static game::ClanTagStyle gamer_profile_get_using_elite_clan_tag(const auto next) {
                    const auto [controller] = next.arguments;

                    return custom(controller) ? game::ClanTagStyle::plain : next();
                }

                static const char* gamer_profile_get_elite_clan_tag_text(const auto next) {
                    const auto [controller] = next.arguments;

                    return custom(controller) ? game::gamer_profile_get_clan_name(controller) : next();
                }

                static std::int32_t cl_get_client_name_colorize(const auto next) {
                    const auto [local, client, name, size, reset] = next.arguments;

                    return retagged(next(), local, client, reset, {name, static_cast<std::size_t>(size)}, name);
                }

                static std::int32_t cl_get_client_name_and_clan_tag_colorize(const auto next) {
                    const auto [local, client, _, _, clan_tag, size, reset] = next.arguments;

                    return retagged(next(), local, client, reset, {clan_tag, static_cast<std::size_t>(size)}, "");
                }

                static std::int32_t lui_push_player_name(const auto next) {
                    const auto [state, _, client] = next.arguments;

                    if (static_cast<std::size_t>(client) >= game::max_clients) {
                        return next();
                    }

                    const auto& holder = game::cg.get()->bgs.clientinfo[client];
                    std::array<char, tagged_capacity> buffer{};
                    const auto name = tagged_into(holder, holder.name, buffer);
                    game::hksi_lua_pushlstring(state, name.data(), name.size());

                    return 1;
                }

                static void client_scr_get_name(const game::Gclient* const client, const game::ClientFields*) {
                    const auto& holder = client->sess.cs;
                    std::array<char, tagged_capacity> buffer{};
                    game::scr_add_string(tagged_into(holder, holder.name, buffer).c_str());
                }

                static void scr_construct_message_string_entity_name(
                    const game::Gentity* const entity,
                    const char*& name
                ) {
                    const auto& holder = entity->client->sess.cs;
                    name = tagged_into(holder, holder.name, message_name).c_str();
                }
            };
        };
    }
}
