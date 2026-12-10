#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "components/menu.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        [[nodiscard]] gui::menu::Page root() {
            gui::menu::Page page{
                .title = "Main Menu",
                .rows = {},
            };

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
                const auto current = settings<gui::menu::Style, gui::menu::Controls>();
                const auto& [style, controls] = current;
                static std::shared_ptr<const Settings> previous;

                const auto changed = previous != current.root;

                if (changed) {
                    previous = current.root;
                }

                shown.frame(controls, style, changed);
            }
        };
    }

    void menu::toast(std::string text) {
        shown.toast(std::move(text));
    }
}
