#include "components/menu.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        [[nodiscard]] gui::menu::Page root() {
            gui::menu::Page page{"Main Menu", {}};

            for (const auto& [section, rows] : menu::sections.entries()) {
                page.rows.push_back(gui::menu::submenu(titled(reflect::enum_name(section).value()), rows));
            }

            return page;
        }

        gui::menu::Menu shown{root};

        struct ModMenu : Component<ModMenu> {
            struct Menu {
                static std::vector<gui::menu::Row> menu() {
                    auto rows = setting_rows<gui::menu::Style>();

                    rows.push_back(setting_row<^^Settings::Menu::controls>());

                    rows.emplace_back("Reset Style", gui::menu::Action{[] {
                        edit_settings([](gui::menu::Style& style) {
                            style = {};
                        });
                        menu::toast("Menu Style Reset");
                    }});

                    return rows;
                }
            };

            static void draw() {
                const auto& [style, controls] = settings<gui::menu::Style, gui::menu::Controls>();

                shown.frame(controls, style);
            }
        };
    }

    void menu::toast(std::string text) {
        shown.toast(std::move(text));
    }
}
