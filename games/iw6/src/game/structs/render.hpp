#pragma once

#include <cstddef>
#include <cstdint>

#include "gui/d3d11/api.hpp"

namespace crystal::game {
    struct GfxBackEndData;
    struct GfxDrawCallOutput;
    struct GfxDrawPrimArgs;
    struct GfxSceneDef;
    struct GfxViewParms;

    struct GfxCmdBufSourceState {
        std::byte unknown_0[0x100];
        float projection[4][4];
        std::byte unknown_140[0x2558];
        const GfxBackEndData* data;
        std::byte unknown_26a0[0x590];
        std::uint32_t render_flags;
    };

    struct GfxCmdBufState {
        ID3D11DeviceContext* context;
        std::byte unknown_8[0x2388];
        ID3D11RasterizerState* rasterizer;
    };

    struct GfxCmdBufContext {
        GfxCmdBufSourceState* source;
        GfxCmdBufState* state;
    };

    using GfxDrawCallback = void(const void*, GfxCmdBufContext);

    static_assert(offsetof(GfxCmdBufSourceState, data) == 0x2698);
    static_assert(offsetof(GfxCmdBufSourceState, render_flags) == 0x2C30);
    static_assert(offsetof(GfxCmdBufState, rasterizer) == 0x2390);
}
