#pragma once

#include <d3d11.h>
#include <functional>

#include "core/error.hpp"
#include "core/scope.hpp"

namespace crystal::gui::d3d11 {
    inline void with_mapping(
        ID3D11DeviceContext& context,
        ID3D11Resource& resource,
        const D3D11_MAP access,
        const std::function_ref<void(const D3D11_MAPPED_SUBRESOURCE&)> use
    ) {
        D3D11_MAPPED_SUBRESOURCE mapped{};
        checked<HResult>(context.Map(&resource, 0u, access, 0u, &mapped));
        const scope_exit unmap{[&] noexcept { context.Unmap(&resource, 0u); }};
        use(mapped);
    }
}
