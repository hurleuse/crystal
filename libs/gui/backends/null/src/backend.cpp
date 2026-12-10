#include <imgui.h>

#include "gui/null/backend.hpp"

namespace crystal::gui::null {
    namespace {
        void settle(ImTextureData& texture) {
            if (texture.Status == ImTextureStatus_WantDestroy) {
                texture.SetTexID(ImTextureID_Invalid);
                texture.SetStatus(ImTextureStatus_Destroyed);
            } else if (texture.Status != ImTextureStatus_Destroyed) {
                texture.SetTexID(ImTextureID{1});
                texture.SetStatus(ImTextureStatus_OK);
            }
        }

        void reset(const ImDrawList*, const ImDrawCmd*) {}
    }

    Backend::Backend(const Capabilities capabilities) : capabilities_{capabilities} {
        ImGui::GetIO().BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        ImGui::GetPlatformIO().DrawCallback_ResetRenderState = reset;
    }

    Backend::~Backend() {
        for (auto* const texture : ImGui::GetPlatformIO().Textures) {
            if (texture->RefCount == 1) {
                texture->SetTexID(ImTextureID_Invalid);
                texture->SetStatus(ImTextureStatus_Destroyed);
            }
        }

        ImGui::GetIO().BackendFlags &= ~ImGuiBackendFlags_RendererHasTextures;
        ImGui::GetPlatformIO().DrawCallback_ResetRenderState = nullptr;
    }

    const Recorded& Backend::last() const {
        return recorded_;
    }

    Capabilities Backend::capabilities() const {
        return capabilities_;
    }

    void Backend::begin_frame() {}

    void Backend::render(ImDrawData& frame) {
        recorded_.indices = 0uz;
        recorded_.captures = 0uz;
        recorded_.applied.clear();

        if (frame.Textures != nullptr) {
            for (auto* const texture : *frame.Textures) {
                settle(*texture);
            }
        }

        for (const auto* const list : frame.CmdLists) {
            for (const auto& command : list->CmdBuffer) {
                if (command.UserCallback == nullptr) {
                    recorded_.indices += command.ElemCount;
                } else if (command.UserCallback != reset) {
                    command.UserCallback(list, &command);
                }
            }
        }
    }

    void Backend::capture() {
        ++recorded_.captures;
    }

    void Backend::apply(const effects::Effect& effect) {
        recorded_.applied.push_back(effect);
    }
}
