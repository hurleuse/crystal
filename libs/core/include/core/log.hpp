#pragma once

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
    // gives.
    void read(std::function_ref<void(const Lines&)> reader);
    void write(Level level, std::string_view message);
    void clear();

    // Opens a console window for an executable that starts without one, so its standard output shows the log.
    void open_console();

    template<Level Severity>
    inline constexpr auto logger = []<typename... Args>(
        const std::format_string<Args...> pattern,
        Args&&... args
    ) static {
        write(Severity, crystal::vformat(pattern.get(), std::make_format_args(args...)));
    };

    inline constexpr auto debug = logger<Level::debug>;
    inline constexpr auto info = logger<Level::info>;
    inline constexpr auto warn = logger<Level::warn>;
    inline constexpr auto error = logger<Level::error>;
}
