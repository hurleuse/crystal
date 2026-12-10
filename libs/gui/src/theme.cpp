#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <imgui.h>
#include <meta>
#include <utility>

#include "core/error.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "gui/theme.hpp"

namespace crystal::gui::theme {
    namespace {
        namespace embedded {
            constexpr unsigned char geist[] = {
#embed <Geist-SemiBold.ttf>
            };

            constexpr unsigned char geist_mono[] = {
#embed <GeistMono-Regular.ttf>
            };

            constexpr unsigned char google_sans[] = {
#embed <GoogleSans-SemiBold.ttf>
            };

            constexpr unsigned char google_sans_code[] = {
#embed <GoogleSansCode-Regular.ttf>
            };
        }

        template<std::meta::info Entry>
        void load() {
            auto& atlas = *ImGui::GetIO().Fonts;

            if constexpr (constexpr auto installed = reflect::annotation_of<Installed>(Entry); installed) {
                const auto path = std::filesystem::path{std::getenv("WINDIR")} / "Fonts" / installed->file;

                checked<NonNull>(atlas.AddFontFromFileTTF(narrow(path.native()).c_str(), font_size));
            } else {
                auto& bytes = [: reflect::member_named(^^embedded, std::meta::identifier_of(Entry)).value() :];
                ImFontConfig config{};
                config.FontDataOwnedByAtlas = false;

                checked<NonNull>(
                    atlas.AddFontFromMemoryTTF(const_cast<unsigned char*>(bytes), sizeof(bytes), font_size, &config)
                );
            }
        }
    }

    ImFont* face(const Font font) {
        return ImGui::GetIO().Fonts->Fonts[static_cast<int>(font)];
    }

    void apply() {
        static constexpr auto entries = std::define_static_array(std::meta::enumerators_of(^^Font));

        []<std::size_t... Index>(std::index_sequence<Index...>) {
            (load<entries[Index]>(), ...);
        }(std::make_index_sequence<entries.size()>{});

        auto& style = ImGui::GetStyle();
        style.ScrollbarSize = 8.0f;
        style.Colors[ImGuiCol_Text] = text;
        style.Colors[ImGuiCol_WindowBg] = surface;
        style.Colors[ImGuiCol_PopupBg] = surface;
        style.Colors[ImGuiCol_FrameBg] = {};
        style.Colors[ImGuiCol_Border] = border;
    }
}
