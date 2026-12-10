#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "core/files.hpp"
#include "core/log.hpp"
#include "core/text.hpp"
#include "game/assets.hpp"
#include "game/game.hpp"
#include "game/structs/assets.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        thread_local struct {
            std::string name;
            std::string text;
            game::LuaFile file;
        } served{};

        std::int32_t reported(game::LuaState& state, const std::int32_t status) {
            if (status != 0) {
                const auto* const message = game::hksi_lua_tolstring(&state, -1, nullptr);

                log::error("lua error: {}", message != nullptr ? message : "not a string");
            }

            return status;
        }

        struct Lui : Component<Lui> {
            struct Hooks {
                static std::int32_t hks_load(
                    const auto next,
                    game::LuaState* const state,
                    const game::HksCompilerSettings* const options,
                    auto,
                    void* const data,
                    const char* const chunk
                ) {
                    const auto& [name, text, file] = served;

                    if (data != &file) {
                        return next();
                    }

                    return reported(*state, game::hksi_hksl_loadbuffer(state, options, text.data(), text.size(), chunk));
                }

                static void lui_cod_init(const auto next) {
                    next();

                    auto* const state = *game::lui_lua_vm.get();
                    game::lui_enter_critical_section("");

                    for (const auto& script : assets::custom_scripts(".lua")) {
                        const auto asset = formatted("{}.lua", script);

                        if (game::lual_loadfile_fast_file(state, asset.c_str()) != 0
                            or reported(*state, game::hksi_lua_pcall(state, 0, 0, 0)) != 0) {
                            game::lua_remove(state, -1);
                        }
                    }

                    game::lui_leave_critical_section();
                }
            };

            struct Assets {
                static std::optional<game::XAssetHeader> lua_file(const char* const asset) {
                    return files::read(asset).transform([asset](std::string source) {
                        auto& [name, text, file] = served;
                        name = asset;
                        text = std::move(source);

                        file = {
                            .name = name.c_str(),
                            .len = static_cast<std::int32_t>(text.size()),
                            .stripping_type = 0,
                            .buffer = text.data(),
                        };

                        return game::XAssetHeader{.lua_file = &file};
                    });
                }
            };
        };
    }
}
