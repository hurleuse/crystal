#include "game/dvar.hpp"

namespace crystal {
    namespace {
        struct Dvar : Component<Dvar> {
            struct Hooks {
                static decltype(auto) dvar_register_new(const auto next) {
                    const auto& [...leading, name, type, flags, value, limits, description] = next.arguments;

                    if (not any_set<dvar::Flags::external>(flags)) {
                        for (const auto& [target, patch] : dvar::overrides) {
                            if (iequals(target, name)) {
                                patch(type, flags, value, limits);
                            }
                        }
                    }

                    return next();
                }

                static void dvar_reregister(const auto next) {
                    dvar_register_new(next);
                }
            };
        };
    }
}
