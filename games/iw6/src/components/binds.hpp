#pragma once

#include <meta>
#include <string_view>
#include <vector>

#include "components/menu.hpp"
#include "core/reflect.hpp"

// Actions of the mod that a player puts on a controller button: a component lists its own in a Binds struct.
namespace crystal::binds {
    struct Crouched {};

    inline constexpr Crouched crouched{};

    using Options = menu::Rows;

    struct Bind {
        std::string_view name;
        void (*run)();
        bool crouched;
        menu::Rows options;
    };

    inline std::vector<Bind> all{};
}

namespace crystal::facets {
    struct Binds {
        template<typename Entries>
        static void install() {
            template for (constexpr auto action : reflect::functions<Entries>) {
                binds::all.push_back({
                    .name = std::define_static_string(std::meta::identifier_of(action)),
                    .run = &[: action :],
                    .crouched = reflect::annotation_of<binds::Crouched>(action).has_value(),
                    .options = reflect::annotation_of<binds::Options>(action).value_or(nullptr),
                });
            }
        }
    };
}
