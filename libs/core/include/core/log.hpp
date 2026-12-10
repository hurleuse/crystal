#pragma once

#include <deque>
#include <format>
#include <functional>
#include <string>
#include <string_view>

namespace crystal::log {
    enum class Level {
        debug,
        info,
        warn,
        error,
    };

    struct Line {
        Level level;
        std::string text;
    };

    using Lines = std::deque<Line>;

    // Every line goes to standard output, to the file named after the executable (.log) and to the backlog read
    // gives. The reader runs with the backlog locked and must not log.
    void read(std::function_ref<void(const Lines&)> reader);
    void write(Level level, std::string_view message);
    void write_formatted(Level level, std::string_view pattern, std::format_args args);
    void write_sinks(Level level, std::string_view message);
    void clear();

    // Opens a console window for an executable that starts without one, so its standard output shows the log.
    void open_console();

    template<Level Severity>
    inline constexpr auto logger = []<typename... Args>(
        const std::format_string<Args...> pattern,
        Args&&... args
    ) static {
        write_formatted(Severity, pattern.get(), std::make_format_args(args...));
    };

    inline constexpr auto debug = logger<Level::debug>;
    inline constexpr auto info = logger<Level::info>;
    inline constexpr auto warn = logger<Level::warn>;
    inline constexpr auto error = logger<Level::error>;
}
