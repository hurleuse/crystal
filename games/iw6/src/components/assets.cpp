#include <cstddef>
#include <optional>

#include "game/assets.hpp"
#include "game/structs/assets.hpp"
#include "plan.hpp"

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
                    const auto index = static_cast<std::size_t>(type);
                    const auto provider = index < assets::providers.size() ? assets::providers[type] : nullptr;
                    const auto header = provider != nullptr ? provider(name) : std::nullopt;

                    return header ? *header : next();
                }
            };
        };
    }
}
