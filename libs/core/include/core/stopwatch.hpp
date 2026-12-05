#pragma once

namespace crystal {
    struct Stopwatch {
        std::chrono::steady_clock::time_point previous = std::chrono::steady_clock::now();

        [[nodiscard]] std::chrono::steady_clock::duration lap() {
            const auto now = std::chrono::steady_clock::now();

            return now - std::exchange(previous, now);
        }
    };
}
