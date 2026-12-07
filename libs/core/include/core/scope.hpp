#pragma once

#include <experimental/scope>

#include "core/scoped_value.hpp"

namespace crystal {
    using std::experimental::scope_exit;
    using std::experimental::scope_fail;
    using std::experimental::scope_success;
}
