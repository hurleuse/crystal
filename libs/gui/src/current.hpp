#pragma once

#include "gui/backend.hpp"
#include "gui/text.hpp"

namespace crystal::gui {
    // The markup of the context, and the backend of the frame that present is building and rendering.
    struct Current {
        Markup markup = unmarked;
        Backend* backend{};
    };

    inline Current current{};
}
