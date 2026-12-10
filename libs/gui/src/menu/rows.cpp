#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/text.hpp"
#include "gui/menu/rows.hpp"

namespace crystal::gui::menu {
    static_assert(slider_step(1.2) == 2.0 and slider_step(46.0) == 50.0 and slider_step(100.0) == 100.0);
    static_assert(range_around(2300.0, 2300.0, true).max == 9200.0f and range_around(0.0, 0.0, true).max == 100.0f);
    static_assert(range_around(-0.5, -0.5, false).min == -2.0f and range_around(2300.0, 0.0, true).step == 50.0f);

    Row::Row(std::string text, Control held) : label{std::move(text)}, control{std::move(held)} {}

    Row::Row(const Row&) = default;
    Row::Row(Row&&) noexcept = default;
    Row& Row::operator=(const Row&) = default;
    Row& Row::operator=(Row&&) noexcept = default;
    Row::~Row() = default;

    Row submenu(std::string title, std::function<std::vector<Row>()> rows) {
        return {
            title,
            Submenu{
                .open = [title = std::move(title), rows = std::move(rows)] {
                    return Page{
                        .title = title,
                        .rows = rows(),
                    };
                }
            },
        };
    }

    Row marked(std::string label, std::function<bool()> chosen, std::function<void()> pick) {
        return {
            std::move(label),
            Readout{
                .shown = [chosen = std::move(chosen)] {
                    return std::string{chosen() ? "Selected" : ""};
                },
                .action = {.run = std::move(pick)},
            },
        };
    }

    std::vector<Row> prefix_tree(
        const std::span<const std::string> names,
        const std::function<void(const std::string&)>& pick,
        const std::size_t words
    ) {
        std::map<std::string_view, std::vector<std::string>> stems{};
        auto unique = names | std::ranges::to<std::vector<std::string_view>>();
        std::ranges::sort(unique);
        const auto repeated = std::ranges::unique(unique);
        unique.erase(repeated.begin(), repeated.end());

        for (const auto name : unique) {
            stems[leading_words(name, words)].emplace_back(name);
        }

        if (stems.size() == 1uz and unique.size() > 1uz) {
            return prefix_tree(names, pick, words + 1uz);
        }

        return stems
            | std::views::transform([&](auto& entry) -> Row {
                auto& [shared, members] = entry;

                if (members.size() == 1uz) {
                    return {members.front(), Action{.run = std::bind_front(pick, std::move(members.front()))}};
                }

                auto title = formatted("{} ({})", shared, members.size());

                return submenu(std::move(title), [pick, members = std::move(members), words] {
                    return prefix_tree(members, pick, words + 1uz);
                });
            })
            | std::ranges::to<std::vector>();
    }
}
