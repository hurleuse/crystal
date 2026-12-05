#include "game/assets.hpp"

namespace crystal {
    namespace {
        struct Assets : Component<Assets> {
            struct Hooks {
                static game::XAssetHeader db_find_x_asset_header(
                    const auto next,
                    const game::XAssetType type,
                    const char* const name,
                    auto
                ) {
                    const auto provider = assets::providers.find(type);
                    const auto header = provider != assets::providers.end() ? provider->second(name) : std::nullopt;

                    return header ? *header : next();
                }
            };
        };
    }
}
