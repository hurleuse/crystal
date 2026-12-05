#include "gui/json.hpp"
#include "settings.hpp"
#include "core/config_json.hpp"

namespace crystal {
    template class config::Stored<Settings>;

    config::Stored<Settings>& stored_settings() {
        static config::Stored<Settings> stored{"config.json"};

        return stored;
    }

    namespace {
        struct Persistence : Component<Persistence> {
            static void post_start() {
                tasks::background.loop(
                    std::bind_front(&config::Stored<Settings>::sync, &stored_settings()),
                    std::chrono::seconds{1}
                );
            }
        };
    }
}
