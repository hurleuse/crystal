#include <format>
#include <string>
#include <string_view>

namespace crystal {
    std::string vformat(const std::string_view pattern, const std::format_args args) {
        return std::vformat(pattern, args);
    }
}
