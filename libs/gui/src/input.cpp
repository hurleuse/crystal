#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <functional>
#include <imgui.h>
#include <inplace_vector>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "claims.hpp"
#include "core/error.hpp"
#include "core/ranges.hpp"
#include "core/text.hpp"
#include "gui/input.hpp"

namespace crystal::gui::input {
    namespace {
        constexpr auto modifiers = 4;
        std::array<bool, modifiers * 2> modifier_keys{};

        static_assert(ImGuiKey_RightSuper - ImGuiKey_LeftCtrl == modifiers * 2 - 1);
        static_assert(ImGuiMod_Super == ImGuiMod_Ctrl << (ImGuiKey_LeftSuper - ImGuiKey_LeftCtrl));
        static_assert(ImGuiMod_Shift == ImGuiMod_Ctrl << ((ImGuiKey_RightShift - ImGuiKey_LeftCtrl) % modifiers));

        [[nodiscard]] bool chord_pressed(const Chord& chord, const bool repeat) {
            return std::ranges::all_of(chord, ImGui::IsKeyDown)
                and std::ranges::any_of(chord, std::bind_back(ImGui::IsKeyPressed, repeat));
        }

        void append(std::span<char> buffer, std::size_t& written, const std::string_view piece) {
            const auto count = std::min(piece.size(), buffer.size() - written);
            std::ranges::copy(piece.substr(0uz, count), buffer.data() + written);
            written += count;
        }

        void apply_event(const KeyEvent event, ImGuiIO& io) {
            if (on_mouse(event.key)) {
                return io.AddMouseButtonEvent(event.key - ImGuiKey_MouseLeft, event.down);
            }

            if (between(event.key, ImGuiKey_LeftCtrl, ImGuiKey_RightSuper)) {
                const auto side = static_cast<std::size_t>(event.key - ImGuiKey_LeftCtrl);
                const auto modifier = side % modifiers;
                modifier_keys[side] = event.down;
                io.AddKeyEvent(
                    static_cast<Key>(ImGuiMod_Ctrl << modifier),
                    modifier_keys[modifier] or modifier_keys[modifier + modifiers]
                );
            }

            io.AddKeyEvent(event.key, event.down);
        }

        void apply_event(const WheelEvent event, ImGuiIO& io) {
            io.AddMouseWheelEvent(0.0f, event.steps);
        }

        void apply_event(const CharEvent event, ImGuiIO& io) {
            io.AddInputCharacterUTF16(event.unit);
        }
    }

    std::optional<Key> key_named(const std::string_view name) {
        return key_span(ImGuiKey_NamedKey_BEGIN, ImGuiKey_NamedKey_END) | find_if([&](const Key key) {
            return iequals(name, std::string_view{ImGui::GetKeyName(key)});
        });
    }

    std::string_view describe(const Binding& binding, const std::span<char> buffer) {
        constexpr std::string_view device{"Gamepad"};
        std::size_t written{};

        for (const auto [chord_index, chord] : std::views::enumerate(binding)) {
            if (chord_index != 0z) {
                append(buffer, written, ", ");
            }

            for (const auto [key_index, key] : std::views::enumerate(chord)) {
                if (key_index != 0z) {
                    append(buffer, written, " + ");
                }

                const std::string_view name{ImGui::GetKeyName(key)};
                append(buffer, written, name.substr(name.starts_with(device) ? device.size() : 0uz));
            }
        }

        return {buffer.data(), written};
    }

    std::string described(const Binding& binding) {
        std::array<char, 256> buffer{};

        return std::string{describe(binding, buffer)};
    }

    bool pressed(const Key key, const bool repeat) {
        return ImGui::IsKeyDown(key) and ImGui::IsKeyPressed(key, repeat);
    }

    bool pressed(const Binding& binding, const bool repeat) {
        return std::ranges::any_of(binding, [repeat](const Chord& chord) {
            return chord_pressed(chord, repeat);
        });
    }

    bool pressed_on_gamepad(const Binding& binding) {
        return std::ranges::any_of(binding, [](const Chord& chord) {
            return std::ranges::all_of(chord, on_gamepad) and chord_pressed(chord, false);
        });
    }

    std::inplace_vector<Key, 16> newly_pressed() {
        using Keys = std::inplace_vector<Key, 16>;
        Keys keys{};

        for (const auto key : key_span(ImGuiKey_NamedKey_BEGIN, ImGuiKey_MouseLeft)) {
            if (ImGui::IsKeyPressed(key, false) and keys.size() < Keys::capacity()) {
                keys.push_back(key);
            }
        }

        return keys;
    }

    std::inplace_vector<char, 32> typed() {
        using Text = std::inplace_vector<char, 32>;
        Text text{};

        for (const auto unit : ImGui::GetIO().InputQueueCharacters) {
            if (between(unit, ' ', '~') and text.size() < Text::capacity()) {
                text.push_back(static_cast<char>(unit));
            }
        }

        return text;
    }

    bool take(const Key key, const bool repeat) {
        claims.add(std::span{&key, 1uz});

        return not ImGui::GetIO().WantCaptureKeyboard and pressed(key, repeat);
    }

    bool take(const Binding& binding, const bool repeat) {
        for (const auto& chord : binding) {
            claims.add(chord);
        }

        return not ImGui::GetIO().WantCaptureKeyboard and pressed(binding, repeat);
    }

    void take_everything() {
        claims.everything = true;
        ImGui::SetNextFrameWantCaptureKeyboard(true);
        ImGui::SetNextFrameWantCaptureMouse(true);
    }

    bool claimed(const Key key, const std::span<const Key> held) {
        if (enforced_everything.load(std::memory_order_acquire)) {
            return true;
        }

        return enforced.with([&](const Claims& last) {
            return withholds(last, key, held);
        });
    }

    bool claimed_everything() {
        return enforced_everything.load(std::memory_order_acquire);
    }

    void post_key(const Key key, const bool down) {
        pending.post(KeyEvent{
            .key = key,
            .down = down,
        });
    }

    void post_wheel(const float steps) {
        pending.post(WheelEvent{.steps = steps});
    }

    void post_character(const wchar_t unit) {
        pending.post(CharEvent{.unit = unit});
    }

    void reset_pending() {
        modifier_keys.fill(false);
        pending.clear();
    }

    void drain_pending(ImGuiIO& io, const bool focused) {
        if (not focused) {
            reset_pending();

            return;
        }

        static std::vector<Event> events{};
        pending.collect(events);

        for (const auto& event : events) {
            std::visit([&io](const auto& item) {
                apply_event(item, io);
            }, event);
        }
    }
}
