#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <string_view>

#include "core/text.hpp"
#include "game/command.hpp"
#include "game/game.hpp"
#include "game/gsc.hpp"
#include "game/player.hpp"
#include "game/structs/assets.hpp"
#include "game/structs/server.hpp"
#include "game/structs/shared.hpp"
#include "memory/address.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        struct Security : Component<Security> {
            struct Hooks {
                static void hud_elem_set_enum_string(
                    game::GameHudelem* const hud,
                    const game::GameHudelemField* const field,
                    const char* const* const names,
                    const std::int32_t count
                ) {
                    const auto value = game::scr_get_string(0u);
                    const std::span choices{names, static_cast<std::size_t>(count)};
                    const auto chosen = std::ranges::find_if(choices, [value](const char* const name) {
                        return iequals(name, value);
                    });

                    if (chosen == choices.end()) {
                        gsc::error(
                            "\"{}\" is not a valid value for hudelem field \"{}\", should be one of {}",
                            value,
                            game::sl_convert_to_string(*field->name),
                            choices
                        );
                    }

                    auto& bits = *(memory::Address{hud} + field->offset).as<std::int32_t*>();

                    bits = (bits & ~(field->mask << field->shift))
                        | (static_cast<std::int32_t>(chosen - choices.begin()) << field->shift);
                }

                static void cmd_lui_notify_server_f(const auto next, game::Gentity* const sender) {
                    const auto args = command::arguments(*game::sv_cmd_args.get());
                    const char* channel{};

                    if (args.size() > 1uz) {
                        game::net_const_string_map_get_string_at_index(
                            game::NetConstStringType::lui,
                            static_cast<std::uint32_t>(std::atoi(args[1])),
                            &channel
                        );
                    }

                    const auto reserved = channel != nullptr and std::string_view{channel} == "end_game";
                    const auto& client = game::svs.get()->clients[player::number(*sender)];

                    if (not reserved or client.header.netchan.remote_address.type == game::Netadrtype::loopback) {
                        next();
                    }
                }
            };
        };
    }
}
