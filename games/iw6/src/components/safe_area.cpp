#include <array>
#include <meta>
#include <string>
#include <string_view>

#include "core/reflect.hpp"
#include "game/dvar.hpp"
#include "game/game.hpp"
#include "memory/patch.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        struct SafeArea : Component<SafeArea> {
            static void post_unpack() {
                memory::skip(game::gamer_profile_safe_area_copy);
            }

            static void main_frame() {
                const auto area = *settings<Settings::SafeArea>();

                reflect::for_each_field<Settings::SafeArea>([&area]<std::meta::info Field> {
                    constexpr std::string_view axis = std::meta::identifier_of(Field);

                    static constexpr std::array mirrors{
                        std::define_static_string("safeArea_" + std::string{axis}),
                        std::define_static_string("safeArea_adjusted_" + std::string{axis}),
                    };

                    for (const auto* const name : mirrors) {
                        dvar::keep(dvar::at(name), area.[: Field :]);
                    }
                });
            }
        };
    }
}
