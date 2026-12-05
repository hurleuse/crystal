namespace crystal {
    namespace {
        constexpr std::array formatted_sinks{
            std::pair{game::printf, log::Level::info},
            std::pair{game::lui_interface_debug_print, log::Level::debug},
        };

        template<log::Level Severity>
        void append(const std::string_view text) {
            thread_local std::string pending{};
            pending += text;

            for (auto end = pending.find('\n'); end != std::string::npos; end = pending.find('\n')) {
                log::write(Severity, std::string_view{pending}.substr(0uz, end));
                pending.erase(0uz, end + 1uz);
            }
        }

        template<log::Level Severity>
        [[gnu::format(printf, 1, 2)]] std::int32_t print(const char* const format, ...) {
            va_list arguments;
            va_list measured;
            va_start(arguments, format);
            va_copy(measured, arguments);

            const auto length = std::vsnprintf(nullptr, 0uz, format, measured);
            std::string text(static_cast<std::size_t>(length), '\0');
            std::vsnprintf(text.data(), text.size() + 1uz, format, arguments);

            va_end(measured);
            va_end(arguments);
            append<Severity>(text);

            return length;
        }

        struct Prints : Component<Prints> {
            struct Hooks {
                static char cl_console_print_add_line(const auto next, auto, auto, const char* const text, auto...) {
                    log::info("{}", trimmed(text));

                    return next();
                }
            };

            static void post_unpack() {
                []<std::size_t... Indices>(std::index_sequence<Indices...>) {
                    (memory::detour<formatted_sinks[Indices].first>(print<formatted_sinks[Indices].second>), ...);
                }(std::make_index_sequence<formatted_sinks.size()>{});

                // Three bytes of `retn 0` leave a detour no room; the jump runs on into the alignment padding.
                memory::reroute(game::lui_interface_warning, [](const char* const text) {
                    append<log::Level::warn>(text);
                });
            }
        };
    }
}
