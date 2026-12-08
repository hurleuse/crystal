namespace crystal {
    namespace {
        constexpr std::array formatted_sinks{
            std::pair{game::printf, log::Level::info},
            std::pair{game::lui_interface_debug_print, log::Level::debug},
        };

        template<log::Level Severity>
        void append(std::string_view text) {
            thread_local std::string pending{};

            if (pending.empty()) {
                for (auto end = text.find('\n'); end != std::string_view::npos; end = text.find('\n')) {
                    log::write(Severity, text.substr(0uz, end));
                    text.remove_prefix(end + 1uz);
                }

                if (not text.empty()) {
                    pending.assign(text);
                }

                return;
            }

            pending += text;

            std::size_t start{};

            for (auto end = pending.find('\n'); end != std::string::npos; end = pending.find('\n', start)) {
                log::write(Severity, std::string_view{pending}.substr(start, end - start));
                start = end + 1uz;
            }

            if (start != 0uz) {
                pending.erase(0uz, start);
            }
        }

        template<log::Level Severity>
        [[gnu::format(printf, 1, 2)]] std::int32_t print(const char* const format, ...) {
            va_list arguments;
            va_list overflow;
            va_start(arguments, format);
            va_copy(overflow, arguments);

            std::array<char, 1024uz> buffer{};
            const auto length = std::vsnprintf(buffer.data(), buffer.size(), format, arguments);
            va_end(arguments);

            if (length >= 0 and static_cast<std::size_t>(length) < buffer.size()) {
                va_end(overflow);
                append<Severity>({buffer.data(), static_cast<std::size_t>(length)});

                return length;
            }

            if (length > 0) {
                std::string text(static_cast<std::size_t>(length), '\0');
                std::vsnprintf(text.data(), text.size() + 1uz, format, overflow);
                va_end(overflow);
                append<Severity>(text);

                return length;
            }

            va_end(overflow);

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
