#include "claims.hpp"
#include "gui/input.hpp"

namespace crystal::gui::input {
    namespace {
        constexpr auto modifiers = 4;

        static_assert(ImGuiKey_RightSuper - ImGuiKey_LeftCtrl == modifiers * 2 - 1);
        static_assert(ImGuiMod_Super == ImGuiMod_Ctrl << (ImGuiKey_LeftSuper - ImGuiKey_LeftCtrl));
        static_assert(ImGuiMod_Shift == ImGuiMod_Ctrl << ((ImGuiKey_RightShift - ImGuiKey_LeftCtrl) % modifiers));
    }

    std::optional<Key> key_named(const std::string_view name) {
        return key_span(ImGuiKey_NamedKey_BEGIN, ImGuiKey_NamedKey_END) | find_if([&](const Key key) {
            return iequals(name, std::string_view{ImGui::GetKeyName(key)});
        });
    }

    std::string described(const Binding& binding) {
        constexpr std::string_view device{"Gamepad"};

        return binding
            | std::views::transform([&](const Chord& chord) {
                return chord
                    | std::views::transform([&](const Key key) {
                        const std::string_view name{ImGui::GetKeyName(key)};

                        return name.substr(name.starts_with(device) ? device.size() : 0uz);
                    })
                    | joined(" + ");
            })
            | joined(", ");
    }

    bool pressed(const Binding& binding, const bool repeat) {
        return std::ranges::any_of(binding, [&](const Chord& chord) {
            return std::ranges::all_of(chord, ImGui::IsKeyDown)
                and std::ranges::any_of(chord, std::bind_back(ImGui::IsKeyPressed, repeat));
        });
    }

    bool pressed_on_gamepad(const Binding& binding) {
        return pressed(binding | std::views::filter([](const Chord& chord) {
            return std::ranges::all_of(chord, on_gamepad);
        }) | std::ranges::to<Binding>());
    }

    std::vector<Key> newly_pressed() {
        return key_span(ImGuiKey_NamedKey_BEGIN, ImGuiKey_MouseLeft)
            | std::views::filter(std::bind_back(ImGui::IsKeyPressed, false))
            | std::ranges::to<std::vector>();
    }

    std::string typed() {
        return ImGui::GetIO().InputQueueCharacters
            | std::views::filter([](const ImWchar unit) {
                return between(unit, ' ', '~');
            })
            | std::ranges::to<std::string>();
    }

    bool take(const Binding& binding, const bool repeat) {
        claims.chords.append_range(binding);

        return not ImGui::GetIO().WantCaptureKeyboard and pressed(binding, repeat);
    }

    void take_everything() {
        claims.everything = true;
        ImGui::SetNextFrameWantCaptureKeyboard(true);
        ImGui::SetNextFrameWantCaptureMouse(true);
    }

    bool claimed(const Key key, const std::span<const Key> held) {
        return enforced.with([&](const Claims& last) {
            return withholds(last, key, held);
        });
    }

    bool claimed_everything() {
        return enforced.with(&Claims::everything);
    }

    void post_key(const Key key, const bool down) {
        pending.post([=](ImGuiIO& io) {
            if (on_mouse(key)) {
                return io.AddMouseButtonEvent(key - ImGuiKey_MouseLeft, down);
            }

            if (between(key, ImGuiKey_LeftCtrl, ImGuiKey_RightSuper)) {
                io.AddKeyEvent(static_cast<Key>(ImGuiMod_Ctrl << ((key - ImGuiKey_LeftCtrl) % modifiers)), down);
            }

            io.AddKeyEvent(key, down);
        });
    }

    void post_wheel(const float steps) {
        pending.post([=](ImGuiIO& io) {
            io.AddMouseWheelEvent(0.0f, steps);
        });
    }

    void post_character(const wchar_t unit) {
        pending.post([=](ImGuiIO& io) {
            io.AddInputCharacterUTF16(unit);
        });
    }
}
