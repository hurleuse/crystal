#include <atomic>
#include <chrono>
#include <functional>
#include <imgui.h>
#include <string_view>
#include <utility>

#include "claims.hpp"
#include "core/error.hpp"
#include "core/scoped_value.hpp"
#include "current.hpp"
#include "gui/overlay.hpp"
#include "gui/theme.hpp"

namespace crystal::gui {
    void unmarked(const std::string_view line, const std::function_ref<void(Run)> emit) {
        emit({
            .color = {},
            .text = line,
        });
    }

    Context::Context(const Markup markup) {
        // The markup, the theme and the key claims are the process's, as ImGui's current context is.
        if (ImGui::GetCurrentContext() != nullptr) {
            panic("a gui::Context exists already");
        }

        ImGui::CreateContext();

        auto& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_HasGamepad;

        theme::apply();
        current.markup = markup;
    }

    Context::~Context() {
        current.markup = unmarked;
        input::reset_pending();
        input::enforced.with([](input::Claims& last) {
            last.clear();
            input::enforced_everything.store(false, std::memory_order_release);
        });
        ImGui::DestroyContext();
    }

    void Context::present(Backend& backend, const Frame& frame, const std::function_ref<void()> paint) {
        const ScopedValue _{current.backend, &backend};
        const auto& [size, cursor, focused, step] = frame;
        const auto measured = std::chrono::duration<float>{watch_.lap()}.count();

        auto& io = ImGui::GetIO();
        io.DisplaySize = size;
        io.DeltaTime = step.value_or(measured);
        ImGui::GetStyle().FontScaleMain = size.y / theme::reference_height;

        io.AddFocusEvent(focused);
        io.AddMousePosEvent(cursor.x, cursor.y);

        input::drain_pending(io, focused);

        backend.begin_frame();
        ImGui::NewFrame();

        paint();

        io.MouseDrawCursor = input::claims.everything;
        input::enforced.with([](input::Claims& last) {
            std::swap(last, input::claims);
            input::enforced_everything.store(last.everything, std::memory_order_release);
        });
        input::claims.clear();

        ImGui::Render();
        backend.render(*ImGui::GetDrawData());
    }
}
