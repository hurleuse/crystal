#pragma once

#include <cstddef>
#include <imgui.h>
#include <vector>

#include "gui/backend.hpp"

namespace crystal::gui::null {
    struct Recorded {
        std::size_t indices;
        std::size_t captures;
        std::vector<effects::Effect> applied;
    };

    // Draws nothing and records what the last frame asked a backend for: the tests' stand-in for a graphics API.
    class Backend final : public gui::Backend {
    public:
        explicit Backend(Capabilities capabilities = {.effects = true});
        ~Backend() override;

        [[nodiscard]] const Recorded& last() const;

        [[nodiscard]] Capabilities capabilities() const override;
        void begin_frame() override;
        void render(ImDrawData& frame) override;
        void capture() override;
        void apply(const effects::Effect& effect) override;

    private:
        Capabilities capabilities_;
        Recorded recorded_{};
    };
}
