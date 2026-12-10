#pragma once

#include <d3d11.h>
#include <imgui.h>
#include <windows.h>

#include "gui/d3d11/backend.hpp"
#include "gui/d3d11/com.hpp"
#include "gui/host/surface.hpp"

namespace crystal::gui::host {
    class Direct3D11 final : public Surface {
    public:
        Direct3D11(HWND window, bool software);

        [[nodiscard]] ID3D11DeviceContext& context() const;

        [[nodiscard]] gui::Backend& backend() override;
        void begin(const ImVec4& clear) override;
        [[nodiscard]] Image pixels() override;
        void show() override;

    private:
        struct Gpu {
            d3d11::Ptr<IDXGISwapChain> swap_chain;
            d3d11::Ptr<ID3D11Device> device;
            d3d11::Ptr<ID3D11DeviceContext> context;
        };

        [[nodiscard]] static Gpu gpu_on(HWND window, bool software);
        [[nodiscard]] d3d11::Ptr<ID3D11Texture2D> back_buffer() const;

        HWND window_;
        Gpu gpu_;
        d3d11::Backend backend_;
    };
}
