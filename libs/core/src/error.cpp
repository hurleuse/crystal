#include <cstddef>
#include <cstdlib>
#include <exception>
#include <format>
#include <stacktrace>
#include <string>
#include <string_view>
#include <system_error>
#include <windows.h>

#include "core/error.hpp"
#include "core/log.hpp"

namespace crystal {
    namespace {
        // What nothing catches ends the process the way a panic does, so the log says what it was and where.
        [[maybe_unused]] const auto stock_terminate = std::set_terminate([] {
            const auto thrown = std::current_exception();

            if (not thrown) {
                panic("std::terminate was called");
            }

            const auto* const known = std::exception_ptr_cast<std::exception>(thrown);

            panic("an exception was not caught: {}", known != nullptr ? known->what() : "not a std::exception");
        });
    }

    void panic_formatted(const std::string_view pattern, const std::format_args args) {
        log::write_sinks(
            log::Level::error,
            std::format("panic: {}\n{}", std::vformat(pattern, args), std::stacktrace::current(2))
        );
        std::abort();
    }

    std::string system_message(const DWORD code) {
        const auto message = std::system_category().message(static_cast<int>(code));

        return code < 0x10000uL ? std::format("{} ({})", message, code) : std::format("{} ({:#010x})", message, code);
    }
}

namespace crystal::reflect {
    void invalid_enum_index(const std::size_t index, const std::size_t slots) {
        panic("enum index {} is outside {} slots", index, slots);
    }
}
