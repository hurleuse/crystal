#pragma once

#include <d3d11.h>
#include <imgui.h>
#include <memory>

#include "gui/backend.hpp"

namespace crystal::gui::d3d11 {
    class Backend final : public gui::Backend {
    public:
        Backend(ID3D11Device& device, ID3D11DeviceContext& immediate);
        ~Backend() override;

        // The next frames are rendered to this swap chain's back buffer. There is none until this is called.
        void target(IDXGISwapChain& swap_chain);

        [[nodiscard]] Capabilities capabilities() const override;
        void begin_frame() override;
        void render(ImDrawData& frame) override;
        void capture() override;
        void apply(const effects::Effect& effect) override;

    private:
        struct State;

        std::unique_ptr<State> state_;
    };
}
