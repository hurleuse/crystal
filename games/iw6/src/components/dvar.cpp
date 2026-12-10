#include "core/bytes.hpp"
#include "core/text.hpp"
#include "game/dvar.hpp"
#include "game/game.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        const game::Dvar* capture_description(const auto next) {
            const auto& [...leading, flags, description] = next.arguments;
            const auto* const dvar = next();

            if (
                dvar != nullptr
                and not any_set<dvar::Flags::external>(flags)
                and description != nullptr
                and *description != '\0'
            ) {
                dvar::record_description(*dvar, description);
            }

            return dvar;
        }

        struct Dvar : Component<Dvar> {
            struct Hooks {
                static const game::Dvar* dvar_register_bool(const auto next) {
                    return capture_description(next);
                }

                static const game::Dvar* dvar_register_color(const auto next) {
                    return capture_description(next);
                }

                static const game::Dvar* dvar_register_enum(const auto next) {
                    return capture_description(next);
                }

                static const game::Dvar* dvar_register_float(const auto next) {
                    return capture_description(next);
                }

                static const game::Dvar* dvar_register_int(const auto next) {
                    return capture_description(next);
                }

                static const game::Dvar* dvar_register_string(const auto next) {
                    return capture_description(next);
                }

                static const game::Dvar* dvar_register_vec2(const auto next) {
                    return capture_description(next);
                }

                static const game::Dvar* dvar_register_vec3(const auto next) {
                    return capture_description(next);
                }

                static const game::Dvar* dvar_register_vec3_color(const auto next) {
                    return capture_description(next);
                }

                static const game::Dvar* dvar_register_vec4(const auto next) {
                    return capture_description(next);
                }

                static decltype(auto) dvar_register_new(const auto next) {
                    const auto& [...leading, name, type, flags, value, limits] = next.arguments;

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
