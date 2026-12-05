namespace crystal {
    namespace {
        thread_local std::string message_name{};

        [[nodiscard]] bool custom(const std::int32_t controller) {
            const auto style = memory::original<game::gamer_profile_get_using_elite_clan_tag>(controller);

            return style == game::ClanTagStyle::none and *game::gamer_profile_get_clan_name(controller) != '\0';
        }

        [[nodiscard]] std::string tagged(const auto& holder, const std::string_view name, const char reset = '7') {
            const std::string_view text{holder.elite_clan_tag_text};
            const auto style = static_cast<game::ClanTagStyle>(holder.use_elite_clan_tag);

            if (text.empty() or style == game::ClanTagStyle::none) {
                return std::string{name};
            }

            if (style == game::ClanTagStyle::plain) {
                return formatted("[{}]{}", text, name);
            }

            return formatted("[^{}{}^{}]{}", style == game::ClanTagStyle::yellow ? '3' : '1', text, reset, name);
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
                copy_terminated(field, tagged(holder, name, reset));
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
                    const auto name = tagged(holder, holder.name);
                    game::hksi_lua_pushlstring(state, name.data(), name.size());

                    return 1;
                }

                static void client_scr_get_name(game::Gclient* const client, const game::ClientFields*) {
                    const auto& holder = client->sess.cs;
                    game::scr_add_string(tagged(holder, holder.name).c_str());
                }

                static void scr_construct_message_string_entity_name(
                    const game::Gentity* const entity,
                    const char*& name
                ) {
                    const auto& holder = entity->client->sess.cs;
                    message_name = tagged(holder, holder.name);
                    name = message_name.c_str();
                }
            };
        };
    }
}
