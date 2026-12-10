#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <inplace_vector>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "components/binds.hpp"
#include "components/class_editor.hpp"
#include "components/menu.hpp"
#include "core/ranges.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "game/game.hpp"
#include "game/killstreak.hpp"
#include "game/localize.hpp"
#include "game/markup.hpp"
#include "game/player.hpp"
#include "game/player_data.hpp"
#include "game/string_table.hpp"
#include "game/structs/server.hpp"
#include "game/weapon.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        using Option = gui::menu::Option<std::string>;
        using player_data::Path;

        enum class WeaponSlot {
            primary,
            secondary,
        };

        enum class Severity {
            error = 1,
            warning = 3,
        };

        struct Issue {
            Severity severity;
            std::string text;
            std::function<std::string()> fix{};
        };

        struct NameTable {
            string_table::Keyed keyed;
            std::int32_t name;
        };

        constexpr auto attachment_slots = 3uz;
        constexpr auto streak_slots = 3uz;
        constexpr auto perk_categories = 7uz;
        constexpr auto perk_tiers = 5uz;
        constexpr auto streak_type_perk = 5uz;
        constexpr auto picked_perks = "abilitiesPicked";
        constexpr auto bonus_perks = "specialistBonusStreaks";
        constexpr auto ability_table = "mp/cacAbilityTable.csv";
        constexpr auto ability_first_row = 2;
        constexpr auto ability_name_column = 2;
        constexpr auto ability_first_column = 4;
        constexpr auto attachment_first_column = 5;
        constexpr auto attachment_group_column = 2;

        constexpr NameTable weapon_names{
            .keyed = weapon::stats_table,
            .name = weapon::display_name_column,
        };
        constexpr NameTable camo_names{
            .keyed = weapon::camo_table,
            .name = weapon::camo_name_column,
        };
        constexpr NameTable attachment_names{
            .keyed = {
                .table = "mp/attachmenttable.csv",
                .key = 4,
            },
            .name = 3,
        };
        constexpr NameTable reticle_names{
            .keyed = {
                .table = "mp/reticleTable.csv",
                .key = 1,
            },
            .name = 2,
        };
        constexpr NameTable perk_names{
            .keyed = {
                .table = "mp/perktable.csv",
                .key = 1,
            },
            .name = 2,
        };

        constexpr std::string_view none{"none"};
        constexpr std::string_view no_perk{"specialty_null"};
        constexpr std::string_view combat_knife{"iw6_knifeonly"};
        constexpr std::string_view overkill_perk{"specialty_twoprimaries"};
        constexpr std::string_view extra_attachment_perk{"specialty_extra_attachment"};
        constexpr std::string_view specialist_suffix{"_ks"};
        constexpr auto specialist = "Specialist";
        constexpr auto unavailable = "Unavailable";
        constexpr auto class_slots = player_data::standard.loadouts + player_data::extended.loadouts;

        constexpr std::array<std::string_view, 4> reticle_optics{"acog", "reflex", "eotech", "hybrid"};
        constexpr std::array<std::string_view, 3> exclusive_attachment_groups{"rail", "barrel", "underbarrel"};

        constexpr std::array equipment{
            std::pair{
                "Lethal",
                std::array{
                    "specialty_null",
                    "frag_grenade_mp",
                    "semtex_mp",
                    "throwingknife_mp",
                    "c4_mp",
                    "proximity_explosive_mp",
                    "mortar_shell_mp",
                },
            },
            std::pair{
                "Tactical",
                std::array{
                    "specialty_null",
                    "flash_grenade_mp",
                    "concussion_grenade_mp",
                    "smoke_grenade_mp",
                    "trophy_mp",
                    "motion_sensor_mp",
                    "thermobaric_grenade_mp",
                },
            },
        };

        constexpr auto perk_cells = std::views::cartesian_product(
            std::views::iota(0uz, perk_categories),
            std::views::iota(0uz, perk_tiers)
        );

        struct Draft : player_data::Loadout {
            using Entry = std::pair<std::vector<std::string>, player_data::AnyValue>;

            std::deque<Entry> values{};

            template<player_data::Value T>
            [[nodiscard]] const T& get(const Path& at) {
                auto found = std::ranges::find(values, at.keys, &Entry::first);

                if (found == values.end()) {
                    values.emplace_back(at.keys, player_data::read<T>(at));
                    found = std::prev(values.end());
                }

                return std::get<T>(found->second);
            }

            template<player_data::Value T>
            void set(const Path& at, const T& value) {
                if (get<T>(at) == value) {
                    return;
                }

                if (const auto found = std::ranges::find(values, at.keys, &Entry::first); found != values.end()) {
                    found->second = value;
                } else {
                    values.emplace_back(at.keys, value);
                }

                player_data::write(at, value);

                if (number < player_data::standard.loadouts) {
                    set(path / "inUse", true);
                }
            }

            void clear(const Path& at) {
                set(at, std::string{none});
            }
        };

        using Shared = std::shared_ptr<Draft>;

        [[nodiscard]] constexpr bool blank(const std::string_view reference) {
            return one_of(reference, "", none);
        }

        [[nodiscard]] constexpr bool firearm(const std::string_view reference) {
            return not blank(reference) and reference != combat_knife;
        }

        [[nodiscard]] std::string numbered(const std::string_view title, const std::size_t index) {
            return formatted("{} {}", title, index + 1uz);
        }

        [[nodiscard]] std::vector<gui::menu::Row> indexed_rows(const std::size_t count, const auto& row) {
            return std::views::iota(0uz, count) | std::views::transform(row) | std::ranges::to<std::vector>();
        }

        [[nodiscard]] std::string class_title(Draft& draft) {
            const auto name = markup::visible(draft.get<std::string>(draft.path / "name"));

            return name.empty() ? numbered("Class", draft.number) : name;
        }

        [[nodiscard]] gui::menu::Row class_slot_row(
            std::string title,
            std::size_t Settings::ClassChange::* const member,
            const std::vector<gui::menu::Option<std::size_t>>& options
        ) {
            gui::menu::Bound<std::size_t> slot{
                .get = [member] {
                    const auto& [change] = settings<Settings::ClassChange>();

                    return std::clamp(change.*member, 1uz, class_slots);
                },
                .set = [member](const std::size_t value) {
                    edit_settings([&](Settings::ClassChange& change) {
                        change.*member = value;
                    });
                },
            };

            return {std::move(title), gui::menu::choice(std::move(slot), options)};
        }

        [[nodiscard]] std::vector<gui::menu::Row> class_change_rows() {
            using Change = Settings::ClassChange;
            auto options = std::views::iota(0uz, class_slots)
                | std::views::transform([](const std::size_t index) {
                    return gui::menu::Option<std::size_t>{
                        .value = index + 1uz,
                        .label = numbered("Class", index),
                    };
                })
                | std::ranges::to<std::vector>();

            if (player_data::has_loadouts()) {
                for (const auto& loadout : player_data::loadouts()) {
                    const auto name = markup::visible(player_data::read<std::string>(loadout.path / "name"));

                    if (not name.empty()) {
                        options[loadout.number].label = formatted("{} - {}", loadout.number + 1uz, name);
                    }
                }
            }

            std::vector<gui::menu::Row> rows{};
            rows.push_back(setting_row<^^Change::mode>());

            if (settings<Change>()->mode == Change::Mode::wrap) {
                rows.push_back(class_slot_row("Start Class", &Change::start, options));
                rows.push_back(class_slot_row("End Class", &Change::end, options));
            } else {
                rows.push_back(class_slot_row("Class", &Change::slot, options));
            }

            return rows;
        }

        template<const NameTable& Source>
        [[nodiscard]] std::string label(const std::string_view reference) {
            if (one_of(reference, "", none, no_perk)) {
                return std::string{gui::menu::none_label};
            }

            const auto key = string_table::value(Source.keyed, reference, Source.name);

            return key and **key != '\0' ? localize::label(*key) : std::string{reference};
        }

        [[nodiscard]] std::string weapon_label(const std::string_view reference) {
            const auto shown = label<weapon_names>(reference);

            return shown == combat_knife ? "Combat Knife" : shown;
        }

        [[nodiscard]] std::string killstreak_label(const std::string_view streak) {
            return blank(streak) ? std::string{gui::menu::none_label} : killstreak::label(streak);
        }

        [[nodiscard]] const char* ability(const std::size_t category, const std::int32_t column) {
            const auto row = ability_first_row + static_cast<std::int32_t>(category);

            return string_table::cell(string_table::find(ability_table), row, column);
        }

        [[nodiscard]] std::string_view perk_at(const std::size_t category, const std::size_t tier) {
            return ability(category, ability_first_column + static_cast<std::int32_t>(tier));
        }

        [[nodiscard]] std::string category_label(const std::size_t category) {
            return localize::label(ability(category, ability_name_column));
        }

        [[nodiscard]] std::optional<Path> perk_path(const Draft& draft, const std::string_view perk) {
            for (const auto [category, tier] : perk_cells) {
                if (perk_at(category, tier) == perk) {
                    return draft.path / picked_perks / category / tier;
                }
            }

            return std::nullopt;
        }

        [[nodiscard]] bool has_perk(Draft& draft, const std::string_view perk) {
            const auto at = perk_path(draft, perk);

            return at and draft.get<bool>(*at);
        }

        [[nodiscard]] std::optional<weapon::Category> weapon_category(const std::string_view reference) {
            return firearm(reference) ? weapon::category_of(reference) : std::nullopt;
        }

        [[nodiscard]] bool needs_overkill(Draft& draft, const WeaponSlot slot, const std::string_view reference) {
            const auto primary = weapon_category(reference).value_or(weapon::Category{}).primary;

            return slot == WeaponSlot::secondary and primary and not has_perk(draft, overkill_perk);
        }

        [[nodiscard]] bool supports_camo(const std::string_view reference, const std::string_view camo) {
            const auto number = blank(camo) ? std::nullopt : weapon::camo_number(camo);

            return number.value_or(0u) == 0u or (firearm(reference) and weapon::supports_camo(reference, *number));
        }

        [[nodiscard]] bool clashes(const std::string_view left, const std::string_view right) {
            const auto group_of = [](const std::string_view attachment) {
                return std::string_view{
                    string_table::value(attachment_names.keyed, attachment, attachment_group_column).value_or("")
                };
            };

            const auto group = group_of(left);

            return left == right
                or (group == group_of(right) and std::ranges::contains(exclusive_attachment_groups, group));
        }

        [[nodiscard]] Path setup_of(const Draft& draft, const WeaponSlot slot) {
            return draft.path / "weaponSetups" / std::to_underlying(slot);
        }

        [[nodiscard]] std::string slot_title(const WeaponSlot slot) {
            return titled(reflect::enum_name(slot).value());
        }

        template<typename T, player_data::Value Stored = T>
        [[nodiscard]] gui::menu::Bound<T> field(const Shared& draft, Path at) {
            return {
                .get = [draft, at] {
                    return static_cast<T>(draft->get<Stored>(at));
                },
                .set = [draft, at = std::move(at)](const T& value) {
                    draft->set(at, static_cast<Stored>(value));
                },
            };
        }

        [[nodiscard]] std::string colored(const Issue& issue) {
            return formatted("^{}{}", std::to_underlying(issue.severity), issue.text);
        }

        [[nodiscard]] Issue cleared(const Shared& draft, Path at, std::string problem, std::string done) {
            return {
                .severity = Severity::error,
                .text = std::move(problem),
                .fix = [draft, at = std::move(at), done = std::move(done)] {
                    draft->clear(at);

                    return done;
                },
            };
        }

        [[nodiscard]] Issue needs_perk(const Shared& draft, const std::string_view perk, const std::string_view name) {
            return {
                .severity = Severity::warning,
                .text = formatted("Needs {}", name),
                .fix = [draft, perk, name] {
                    if (const auto at = perk_path(*draft, perk)) {
                        draft->set(*at, true);
                    }

                    return formatted("Enabled {}", name);
                },
            };
        }

        [[nodiscard]] std::vector<Issue> weapon_issues(const Shared& draft, const WeaponSlot slot) {
            const auto setup = setup_of(*draft, slot);
            const auto attachment = setup / "attachment";
            const auto& selected = draft->get<std::string>(setup / "weapon");
            const auto category = weapon_category(selected);
            const auto primary = category and category->primary;

            std::array<std::string_view, attachment_slots> attachments{};
            std::inplace_vector<std::size_t, attachment_slots> fitted{};

            for (const auto index : std::views::iota(0uz, attachment_slots)) {
                attachments[index] = draft->get<std::string>(attachment / index);

                if (not blank(attachments[index])) {
                    fitted.push_back(index);
                }
            }

            std::vector<Issue> issues{};

            if (slot == WeaponSlot::primary and category and not primary) {
                issues.push_back({
                    .severity = Severity::error,
                    .text = "Not a primary weapon",
                });
            }

            if (needs_overkill(*draft, slot, selected)) {
                issues.push_back(needs_perk(draft, overkill_perk, "Overkill"));
            }

            if (not supports_camo(selected, draft->get<std::string>(setup / "camo"))) {
                issues.push_back(cleared(draft, setup / "camo", "Unsupported camo", "Cleared unsupported camo"));
            }

            const auto optic = std::ranges::find_first_of(attachments, reticle_optics) != attachments.end();

            if (not blank(draft->get<std::string>(setup / "reticle")) and not optic) {
                issues.push_back(cleared(draft, setup / "reticle", "Reticle needs an optic", "Cleared reticle"));
            }

            for (const auto [left, right] : std::views::cartesian_product(fitted, fitted)) {
                if (left < right and clashes(attachments[left], attachments[right])) {
                    const auto duplicate = attachments[left] == attachments[right];

                    issues.push_back(cleared(
                        draft,
                        attachment / right,
                        duplicate ? "Duplicate attachment" : "Conflicting attachments",
                        duplicate ? "Removed duplicate attachment" : "Removed conflicting attachment"
                    ));

                    break;
                }
            }

            const auto limit = slot == WeaponSlot::primary or primary ? 2uz : 1uz;

            if (fitted.size() > limit + 1uz) {
                issues.push_back(cleared(
                    draft,
                    attachment / fitted.back(),
                    "Too many attachments",
                    "Removed extra attachment"
                ));
            } else if (fitted.size() > limit) {
                if (const auto extra = perk_path(*draft, extra_attachment_perk);
                    extra and not draft->get<bool>(*extra)) {
                    issues.push_back(needs_perk(draft, extra_attachment_perk, "Extra Attachment"));
                }
            }

            if (player::connected(player::local()) and firearm(selected) and not weapon::from_reference(selected)) {
                issues.push_back({
                    .severity = Severity::error,
                    .text = "Unavailable on this map",
                });
            }

            const auto& primary_weapon = draft->get<std::string>(setup_of(*draft, WeaponSlot::primary) / "weapon");

            if (slot == WeaponSlot::secondary and firearm(selected) and selected == primary_weapon) {
                issues.push_back({
                    .severity = Severity::error,
                    .text = "Same as primary",
                });
            }

            return issues;
        }

        [[nodiscard]] std::vector<Issue> class_issues(const Shared& draft) {
            std::vector<Issue> issues{};

            for (const auto slot : reflect::enumerators<WeaponSlot>) {
                for (auto& issue : weapon_issues(draft, slot)) {
                    issue.text = formatted("{}: {}", slot_title(slot), issue.text);
                    issues.push_back(std::move(issue));
                }
            }

            return issues;
        }

        [[nodiscard]] gui::menu::Row status_row(std::function<std::vector<Issue>()> collect) {
            return {
                "Status",
                gui::menu::Readout{
                    .shown = [collect] {
                        const auto issues = collect();
                        const auto more = issues.size() > 1uz ? formatted(" ^7(+{})", issues.size() - 1uz) : "";

                        return issues.empty() ? std::string{"^2Supported"} : colored(issues.front()) + more;
                    },
                    .action = {.run = [collect = std::move(collect)] {
                        for (const auto& front : collect() | std::views::take(1uz)) {
                            menu::toast(front.fix ? front.fix() : colored(front));
                        }
                    }},
                },
            };
        }

        [[nodiscard]] std::vector<Option> allowed(
            const Path& at,
            std::ranges::input_range auto&& candidates,
            std::string Option::* const distinct = &Option::value
        ) {
            const auto values = player_data::enum_values(at);
            std::vector<Option> options{};

            for (auto&& option : candidates) {
                if (std::ranges::binary_search(values, option.value)
                    and not std::ranges::contains(options, option.*distinct, distinct)) {
                    options.push_back(std::forward<decltype(option)>(option));
                }
            }

            return options;
        }

        [[nodiscard]] std::vector<Option> offered(
            const Path& at,
            std::ranges::viewable_range auto&& references,
            const auto& name
        ) {
            return allowed(
                at,
                std::views::concat(std::views::single(none), std::forward<decltype(references)>(references))
                    | std::views::transform([&name](const std::string_view reference) {
                        return Option{
                            .value = std::string{reference},
                            .label = name(reference),
                        };
                    })
            );
        }

        [[nodiscard]] gui::menu::Row choice_row(
            std::string title,
            const Shared& draft,
            const Path& at,
            std::vector<Option> options,
            std::string (*const fallback)(std::string_view)
        ) {
            auto current = field<std::string>(draft, at);

            if (auto existing = current.get(); not std::ranges::contains(options, existing, &Option::value)) {
                auto shown = fallback(existing);
                options.insert(
                    options.begin(),
                    Option{
                        .value = std::move(existing),
                        .label = std::move(shown),
                    }
                );
            }

            return {std::move(title), gui::menu::choice(std::move(current), std::move(options))};
        }

        [[nodiscard]] std::vector<Option> weapon_attachments(const Path& setup, const std::string_view selected) {
            const auto& stats = string_table::find(weapon::stats_table.table);
            const auto row = string_table::find_row(stats, weapon::stats_table.key, selected);

            return offered(
                setup / "attachment" / 0,
                std::views::iota(attachment_first_column, row ? stats.column_count : attachment_first_column)
                    | std::views::transform([&stats, &row](const std::int32_t column) {
                        return std::string_view{string_table::cell(stats, *row, column)};
                    })
                    | std::views::filter([](const std::string_view attachment) {
                        return std::ranges::contains(string_table::keys(attachment_names.keyed), attachment);
                    }),
                label<attachment_names>
            );
        }

        void select_weapon(const Shared& draft, const WeaponSlot slot, const std::string& next) {
            const auto setup = setup_of(*draft, slot);

            if (draft->get<std::string>(setup / "weapon") == next) {
                return;
            }

            draft->set(setup / "weapon", next);

            for (const auto index : std::views::iota(0uz, attachment_slots)) {
                draft->clear(setup / "attachment" / index);
            }

            draft->clear(setup / "reticle");

            if (not supports_camo(next, draft->get<std::string>(setup / "camo"))) {
                draft->clear(setup / "camo");
            }

            if (needs_overkill(*draft, slot, next)) {
                menu::toast("^3Secondary needs Overkill perk");
            }
        }

        [[nodiscard]] std::vector<gui::menu::Row> weapon_picker_rows(const Shared& draft, const WeaponSlot slot) {
            const auto at = setup_of(*draft, slot) / "weapon";
            const auto overkill = has_perk(*draft, overkill_perk);

            const gui::menu::Bound<std::string> chosen{
                .get = field<std::string>(draft, at).get,
                .set = std::bind_front(select_weapon, draft, slot),
            };

            auto rows = gui::menu::marked(chosen, offered(at, std::views::single(combat_knife), weapon_label));
            auto ordered = weapon::categories | std::ranges::to<std::vector>();
            const auto primaries = std::ranges::stable_partition(ordered, std::not_fn(&weapon::Category::primary));

            for (const auto& category : slot == WeaponSlot::primary ? primaries : std::ranges::subrange{ordered}) {
                const auto weapons = weapon::listings(category) | std::views::transform([](const auto& listing) {
                    return Option{
                        .value = std::string{listing.reference},
                        .label = localize::label(listing.name),
                    };
                });

                auto options = allowed(at, weapons, &Option::label);

                if (options.empty()) {
                    continue;
                }

                auto title = localize::label(category.caption);
                const auto marked = slot == WeaponSlot::secondary and category.primary and not overkill;
                auto row_label = marked ? formatted("{} ^3(Overkill)", title) : title;

                rows.emplace_back(
                    std::move(row_label),
                    gui::menu::Submenu{.open = [chosen, title = std::move(title), options = std::move(options)] {
                        return gui::menu::Page{
                            .title = title,
                            .rows = gui::menu::marked(chosen, options),
                        };
                    }}
                );
            }

            return rows;
        }

        [[nodiscard]] gui::menu::Page weapon_page(const Shared& draft, const WeaponSlot slot) {
            const auto setup = setup_of(*draft, slot);
            const auto& selected = draft->get<std::string>(setup / "weapon");
            const auto attachments = weapon_attachments(setup, selected);
            const auto fits = attachments.size() > 1uz;

            std::vector<gui::menu::Row> rows{};
            rows.push_back(gui::menu::submenu("Weapon", std::bind_front(weapon_picker_rows, draft, slot)));

            rows.append_range(
                indexed_rows(fits ? attachment_slots : 0uz, [&](const std::size_t index) {
                    const auto at = setup / "attachment" / index;

                    return choice_row(numbered("Attachment", index), draft, at, attachments, label<attachment_names>);
                }) | std::views::as_rvalue
            );

            auto camos = offered(
                setup / "camo",
                string_table::keys(camo_names.keyed) | std::views::filter(std::bind_front(supports_camo, selected)),
                label<camo_names>
            );

            if (camos.size() > 1uz or not blank(draft->get<std::string>(setup / "camo"))) {
                rows.push_back(choice_row("Camo", draft, setup / "camo", std::move(camos), label<camo_names>));
            }

            if (fits) {
                const auto at = setup / "reticle";
                auto reticles = offered(at, string_table::keys(reticle_names.keyed), label<reticle_names>);

                rows.push_back(choice_row("Reticle", draft, at, std::move(reticles), label<reticle_names>));
            }

            rows.push_back(status_row(std::bind_front(weapon_issues, draft, slot)));

            return {
                .title = blank(selected) ? slot_title(slot) : weapon_label(selected),
                .rows = std::move(rows),
            };
        }

        [[nodiscard]] std::vector<gui::menu::Row> equipment_rows(const Shared& draft) {
            return equipment
                | std::views::enumerate
                | std::views::transform([&draft](const auto& indexed) {
                    const auto& [perk, slot] = indexed;
                    const auto& [title, items] = slot;
                    const auto at = draft->path / "perks" / perk;
                    auto options = allowed(at, items | std::views::transform([](const std::string_view item) {
                        return Option{
                            .value = std::string{item},
                            .label = label<perk_names>(item),
                        };
                    }));

                    return choice_row(title, draft, at, std::move(options), label<perk_names>);
                })
                | std::ranges::to<std::vector>();
        }

        [[nodiscard]] std::vector<gui::menu::Row> perk_grid_rows(const Shared& draft, const char* const grid) {
            auto rows = indexed_rows(perk_categories, [&draft, grid](const std::size_t category) {
                return gui::menu::submenu(category_label(category), [draft, grid, category] {
                    return indexed_rows(perk_tiers, [&draft, grid, category](const std::size_t tier) {
                        return gui::menu::Row{
                            label<perk_names>(perk_at(category, tier)),
                            gui::menu::Toggle{field<bool>(draft, draft->path / grid / category / tier)},
                        };
                    });
                });
            });

            rows.emplace_back("Clear All", gui::menu::Action{[draft, grid] {
                for (const auto [category, tier] : perk_cells) {
                    draft->set(draft->path / grid / category / tier, false);
                }
            }});

            return rows;
        }

        [[nodiscard]] gui::menu::Page specialist_streak_page(const Shared& draft, const std::size_t index) {
            const auto at = draft->path / "specialistStreaks" / index;
            const auto chosen = field<std::string>(draft, at);
            auto rows = gui::menu::marked(chosen, offered(at, std::views::empty<std::string_view>, label<perk_names>));

            for (const auto category : std::views::iota(0uz, perk_categories)) {
                const auto streak = [category](const std::size_t tier) {
                    const auto perk = perk_at(category, tier);

                    return Option{
                        .value = formatted("{}{}", perk, specialist_suffix),
                        .label = label<perk_names>(perk),
                    };
                };

                auto perks = allowed(at, std::views::iota(0uz, perk_tiers) | std::views::transform(streak));

                if (not perks.empty()) {
                    rows.push_back(gui::menu::submenu(category_label(category), [chosen, perks = std::move(perks)] {
                        return gui::menu::marked(chosen, perks);
                    }));
                }
            }

            const auto current = chosen.get();
            const auto perk = current.substr(0uz, current.size() - specialist_suffix.size());

            return {
                .title = blank(current) ? numbered("Streak", index) : label<perk_names>(perk),
                .rows = std::move(rows),
            };
        }

        [[nodiscard]] std::vector<gui::menu::Row> specialist_rows(const Shared& draft) {
            auto rows = indexed_rows(streak_slots, [&draft](const std::size_t index) {
                return gui::menu::Row{
                    numbered("Streak", index),
                    gui::menu::Submenu{.open = std::bind_front(specialist_streak_page, draft, index)},
                };
            });

            rows.append_range(
                indexed_rows(streak_slots, [&draft](const std::size_t index) {
                    return gui::menu::Row{
                        numbered("Streak", index) + " Kills",
                        gui::menu::Slider{
                            .value = field<float, std::int32_t>(draft, draft->path / "specialistStreakKills" / index),
                            .range = {
                                .min = 1.0f,
                                .max = 20.0f,
                                .step = 1.0f,
                            },
                        },
                    };
                }) | std::views::as_rvalue
            );

            rows.push_back(gui::menu::submenu("Bonus Perks", std::bind_front(perk_grid_rows, draft, bonus_perks)));

            return rows;
        }

        [[nodiscard]] std::vector<gui::menu::Row> killstreaks_rows(const Shared& draft) {
            const auto type = draft->path / "perks" / streak_type_perk;

            const auto packages = killstreak::packages | std::views::transform([](const killstreak::Package& package) {
                return Option{
                    .value = package.ref,
                    .label = package.title,
                };
            });

            auto strikes = allowed(type, std::views::concat(packages, std::array{
                Option{
                    .value = "streaktype_specialist",
                    .label = specialist,
                },
                Option{
                    .value = std::string{no_perk},
                    .label = std::string{gui::menu::none_label},
                },
            }));

            std::vector<gui::menu::Row> rows{};
            rows.push_back(choice_row("Strike Package", draft, type, std::move(strikes), label<perk_names>));

            for (const auto& package : killstreak::packages) {
                rows.push_back(gui::menu::submenu(package.title, [draft, &package] {
                    const auto streaks = draft->path / package.field;
                    const auto options = offered(streaks / 0, package.streaks, killstreak_label);

                    return indexed_rows(streak_slots, [&](const std::size_t index) {
                        return choice_row(numbered("Streak", index), draft, streaks / index, options, killstreak_label);
                    });
                }));
            }

            rows.push_back(gui::menu::submenu(specialist, std::bind_front(specialist_rows, draft)));

            return rows;
        }

        [[nodiscard]] gui::menu::Page class_page(const Shared& draft) {
            auto name = draft->path / "name";
            const auto limit = player_data::string_limit(name);

            std::vector<gui::menu::Row> rows{};
            rows.emplace_back(
                "Name",
                gui::menu::Text{
                    .value = {
                        .get = [draft, name] {
                            return markup::visible(draft->get<std::string>(name));
                        },
                        .set = [draft, name = std::move(name)](const std::string& typed) {
                            if (const auto cleaned = markup::visible(typed); not cleaned.empty()) {
                                draft->set(name, cleaned);
                            }
                        },
                    },
                    .limit = limit,
                }
            );

            for (const auto slot : reflect::enumerators<WeaponSlot>) {
                rows.emplace_back(
                    slot_title(slot),
                    gui::menu::Submenu{.open = std::bind_front(weapon_page, draft, slot)}
                );
            }

            rows.push_back(gui::menu::submenu("Equipment", std::bind_front(equipment_rows, draft)));
            rows.push_back(gui::menu::submenu("Perks", std::bind_front(perk_grid_rows, draft, picked_perks)));
            rows.push_back(gui::menu::submenu("Killstreaks", std::bind_front(killstreaks_rows, draft)));
            rows.push_back(status_row(std::bind_front(class_issues, draft)));

            if (player::connected(player::local())) {
                rows.emplace_back("Equip", gui::menu::Action{.run = [draft] {
                    const auto issues = class_issues(draft);
                    player::call(player::local(), "class_change::equip_class", draft->number);

                    menu::toast(
                        issues.empty() ? formatted("Equipped {}", class_title(*draft)) : colored(issues.front())
                    );
                }});
            }

            return {
                .title = class_title(*draft),
                .rows = std::move(rows),
            };
        }

        [[nodiscard]] std::vector<gui::menu::Row> class_rows() {
            return player_data::loadouts()
                | std::views::transform([](player_data::Loadout& loadout) {
                    const auto group = loadout.path.group;
                    auto draft = std::make_shared<Draft>(std::move(loadout));
                    auto title = class_title(*draft);

                    return gui::menu::Row{
                        std::move(title),
                        gui::menu::Submenu{.open = gui::menu::available(
                            [group] {
                                return player_data::has_loadouts()
                                    and game::live_storage_get_stats_group_for_game_mode() == group;
                            },
                            unavailable,
                            std::bind_front(class_page, std::move(draft))
                        )},
                    };
                })
                | std::ranges::to<std::vector>();
        }

        struct ClassEditor : Component<ClassEditor> {
            struct Builtins {
                static void report_missing_weapons(
                    game::Gentity& self,
                    const std::optional<std::string_view> primary,
                    const std::optional<std::string_view> secondary
                ) {
                    if (player::number(self) != player::local()) {
                        return;
                    }

                    const auto names = std::array{primary, secondary}
                        | std::views::join
                        | std::views::transform(weapon_label)
                        | joined(", ");

                    menu::toast(formatted("^1Not given: {}", names));
                }
            };

            struct Binds {
                [[=binds::Options{class_change_rows}]] static void class_change() {
                    const auto local = player::local();

                    if (not player::connected(local) or not player_data::has_loadouts()) {
                        return;
                    }

                    const auto& [change] = settings<Settings::ClassChange>();
                    const auto wrapping = change.mode == Settings::ClassChange::Mode::wrap;
                    const auto first = std::clamp(wrapping ? change.start : change.slot, 1uz, class_slots);
                    const auto last = std::clamp(wrapping ? change.end : change.slot, 1uz, class_slots);
                    const auto [low, high] = std::minmax(first, last);
                    auto slots = player_data::loadouts()
                        | std::views::transform(&player_data::Loadout::number)
                        | std::views::filter([low, high](const std::size_t number) {
                            return low <= number + 1uz and number + 1uz <= high;
                        })
                        | std::ranges::to<std::vector>();

                    if (slots.empty()) {
                        return menu::toast("No Classes Available");
                    }

                    if (first > last) {
                        std::ranges::reverse(slots);
                    }

                    player::call(local, "class_change::equip_next_class", std::move(slots));
                }
            };
        };
    }

    gui::menu::Row class_editor::row() {
        return gui::menu::submenu("Class Editor", player_data::has_loadouts, class_rows, unavailable);
    }
}
