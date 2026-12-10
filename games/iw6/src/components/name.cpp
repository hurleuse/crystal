#include <array>
#include <cstdint>

#include "core/bytes.hpp"
#include "game/dvar.hpp"
#include "game/game.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        struct Name : Component<Name> {
            struct Hooks {
                static const char* live_get_local_client_name(const std::int32_t) {
                    return dvar::get<const char*>(dvar::at("name"));
                }
            };

            struct Dvars {
                static void name(dvar::Definition<dvar::Type::string>& definition) {
                    static std::array<char, 32> steam_name{};

                    game::com_clean_name(
                        (*game::live_steam_client.get())->persona_name,
                        steam_name.data(),
                        static_cast<std::int32_t>(steam_name.size())
                    );

                    definition.flags = with_flags<dvar::Flags::archive>(definition.flags);
                    definition.value = steam_name.data();
                }
            };
        };
    }
}
