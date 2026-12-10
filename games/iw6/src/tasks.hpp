#pragma once

#include "core/scheduler.hpp"

namespace crystal::tasks {
    // Run once a frame on the game's main thread.
    inline scheduler::Queue main{};

    // Run once a server frame, where entity and script calls are legal.
    inline scheduler::Queue server{};

    // Run on a thread of the mod's own.
    inline scheduler::Queue background{};
}
