#include "components/menu.hpp"
#include "components/weapon_editor.hpp"
#include "game/assets.hpp"
#include "game/gsc.hpp"
#include "game/localize.hpp"
#include "game/weapon.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        using Value = Settings::Value;

        struct Cell;

        struct Field {
            std::string_view path;
            std::size_t group;
            std::span<const std::size_t> hops;
            std::size_t offset;
            Value (*read)(const Cell&);
            bool (*write)(const Cell&, const Value&);
            std::optional<Value> (*scaled)(const Cell&, double);
            gui::menu::Control (*control)(const gui::menu::Bound<Value>&, const Cell&);
        };

        using Combo = std::array<std::uint16_t, 2>;
        using Group = std::variant<std::size_t, Combo>;

        struct Cell {
            std::string key;
            const Field* field;
            std::string_view title;
            Group group;
            memory::Address address;
            Value original{};
        };

        constexpr auto acronyms = std::to_array<std::string_view>(
            {"ads", "ai", "ap", "dof", "fov", "hud", "mg", "smg", "ui"}
        );
        constexpr std::string_view axes{"xyz"};

        constexpr auto factors = std::to_array({0.0, 0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 3.0, 5.0, 10.0});
        constexpr auto unloaded = "Not Loaded";

        constexpr auto locked = std::to_array({
            ^^game::WeaponCompleteDef::anim_overrides,
            ^^game::WeaponCompleteDef::sound_overrides,
            ^^game::WeaponCompleteDef::fx_overrides,
            ^^game::WeaponCompleteDef::reload_overrides,
            ^^game::WeaponCompleteDef::notetrack_overrides,
            ^^game::WeaponCompleteDef::alt_weapon,
            ^^game::WeaponDef::i_ammo_index,
            ^^game::WeaponDef::i_clip_index,
            ^^game::WeaponDef::i_shared_ammo_cap_index,
            ^^game::WeaponDef::i_damage_type,
            ^^game::WeaponDef::f_oo_pos_anim_length,
            ^^game::WeaponAttachment::type,
            ^^game::WeaponAttachment::weapon_type,
            ^^game::WeaponAttachment::weap_class,
            ^^game::WeaponAttachment::load_index,
            ^^game::ReloadStateTimerEntry::attachment,
        });

        constexpr auto rules = std::to_array<std::pair<std::string_view, std::string_view>>({
            {"akimbo", "akimbo"},
            {"timers", "state_timers. raise_time"},
            {"melee", "melee knife"},
            {"hud", "icon ammo_counter low_ammo_warning ammo_reserve_display crosshair_color"},
            {"explosives", "explosi expl_ damage_cone detonat stick airburst cook_off rolling_grenade throw"},
            {"turret", "turret"},
            {"projectile", "proj missile steering time_to_accelerate ricochet lockon"},
            {"recoil", "kick scatter"},
            {"spread", "spread"},
            {"sway", "sway idle bob gun_max scope_drift"},
            {
                "aim_assist",
                "aim_assist auto_aim aim_padding crosshair_range _arc turn_speed convergence suppress_time max_range "
                "fight_dist max_dist jitter scan anim_hor_rotate position_dist position_reload accuracy",
            },
            {"mobility", "move_speed_scale sprint_duration stance blocks_prone freeze_movement"},
            {"ammo", "ammo clip shot_count reload"},
            {"damage", "damage penetrat destabiliz armor rifle_bullet impact shatter"},
            {"aiming", "ads zoom dof reticle overlay breath thermal aim_down_sight aim_pitch crosshair outline"},
            {"view_model", "_move _rot _ofs pos_ view_model strafe"},
            {"firing", "fire firing burst rechamber bolt silenced"},
        });

        [[nodiscard]] constexpr std::string captioned(const std::string_view identifier) {
            const auto prefixed = identifier.find('_') == 1uz and std::string_view{"bfiv"}.contains(identifier.front());

            return titled(identifier.substr(prefixed ? 2uz : 0uz), acronyms);
        }

        static_assert(captioned("f_ads_zoom_fov") == "ADS Zoom FOV" and captioned("small_") == "Small");
        static_assert(captioned("sprint_in_time") == "Sprint in Time" and captioned("burst_2") == "Burst 2");

        template<typename T>
        concept Scalar = std::same_as<T, bool>
            or std::same_as<T, std::int32_t>
            or std::same_as<T, float>
            or std::same_as<T, game::XModel*>
            or (reflect::Enumeration<T> and std::same_as<std::underlying_type_t<T>, std::int32_t>);

        [[nodiscard]] consteval bool followed(const std::meta::info member) {
            const auto type = std::meta::type_of(member);
            const auto target = std::meta::remove_pointer(type);

            return std::meta::is_pointer_type(type)
                and std::meta::is_class_type(target)
                and not assets::is_asset(target)
                and not std::ranges::contains(locked, member);
        }

        [[nodiscard]] std::string label(const Cell& cell) {
            const auto named = captioned(cell.key.substr(cell.key.rfind('.') + 1uz));

            return cell.title.empty() ? named : formatted("{} {}", captioned(cell.title), named);
        }

        template<Scalar T>
        [[nodiscard]] Value read(const Cell& cell) {
            const auto held = *cell.address.as<const T*>();

            if constexpr (std::same_as<T, game::XModel*>) {
                return std::string{held != nullptr ? held->name : ""};
            } else {
                return static_cast<double>(held);
            }
        }

        template<Scalar T>
        bool write(const Cell& cell, const Value& value) {
            if (read<T>(cell) == value) {
                return false;
            }

            auto& held = *cell.address.as<T*>();

            if constexpr (std::same_as<T, game::XModel*>) {
                const auto& wanted = std::get<std::string>(value);

                if (not wanted.empty() and not game::db_x_asset_exists(game::XAssetType::xmodel, wanted.c_str())) {
                    return write<T>(cell, cell.original);
                }

                held = wanted.empty() ? nullptr : assets::stock(game::XAssetType::xmodel, wanted.c_str()).model;
            } else {
                held = static_cast<T>(std::get<double>(value));
            }

            return std::same_as<T, game::XModel*>;
        }

        template<Scalar T>
        [[nodiscard]] std::optional<Value> scaled(const Cell& cell, const double scale) {
            if constexpr (std::same_as<T, std::int32_t> or std::same_as<T, float>) {
                const auto exact = std::get<double>(cell.original) * scale;

                return std::integral<T> ? std::round(exact) : exact;
            } else {
                return std::nullopt;
            }
        }

        template<Scalar T>
        [[nodiscard]] gui::menu::Control widget(const gui::menu::Bound<Value>& value, const Cell& cell) {
            if constexpr (reflect::Enumeration<T>) {
                const auto options = reflect::named_enumerators<T>
                    | std::views::transform([](const auto& entry) {
                        const auto& [option, name] = entry;

                        return gui::menu::Option<Value>{
                            .value = static_cast<double>(option),
                            .label = captioned(name),
                        };
                    })
                    | std::ranges::to<std::vector>();

                return gui::menu::choice(value, options);
            } else if constexpr (std::same_as<T, bool>) {
                return gui::menu::Toggle{gui::menu::adapted<bool>(
                    value,
                    [](const Value& held) {
                        return std::get<double>(held) != 0.0;
                    },
                    [](Value, const bool on) {
                        return Value{on ? 1.0 : 0.0};
                    }
                )};
            } else if constexpr (std::same_as<T, game::XModel*>) {
                const auto pick = [value, title = label(cell)](const std::string& name) {
                    value.set(name);
                    menu::toast(formatted("{} Set to {}", title, name));
                };

                return gui::menu::Submenu{[value, pick, stock = std::get<std::string>(cell.original)] {
                    std::vector<gui::menu::Row> rows{
                        {formatted("Stock ({})", stock), gui::menu::Action{std::bind_front(pick, stock)}},
                    };

                    rows.append_range(gui::menu::prefix_tree(
                        assets::loaded<game::XModel>(game::XAssetType::xmodel)
                            | std::views::transform(&game::XModel::name)
                            | std::ranges::to<std::vector<std::string>>(),
                        pick
                    ));

                    return gui::menu::Page{std::get<std::string>(value.get()), std::move(rows)};
                }};
            } else {
                const auto base = std::get<double>(cell.original);
                const auto range = gui::menu::range_around(base, std::get<double>(value.get()), std::integral<T>);

                return gui::menu::Slider{
                    .value = gui::menu::adapted<float>(
                        value,
                        [](const Value& held) {
                            return static_cast<float>(std::get<double>(held));
                        },
                        [base, range](Value, const float next) {
                            const auto exact = std::integral<T> ? std::round(double{next}) : double{next};

                            return Value{std::abs(exact - base) < double{range.step} / 2.0 ? base : exact};
                        }
                    ),
                    .range = range,
                };
            }
        }

        template<typename Catalog, typename T, const char* Prefix = std::define_static_string("")>
        [[nodiscard]] consteval std::vector<Field> collect(
            const std::vector<std::size_t>& hops = {},
            const std::size_t base = 0uz
        ) {
            std::vector<Field> found{};

            template for (constexpr auto member : reflect::fields<T>) {
                using Type = [: std::meta::type_of(member) :];
                using Target = std::remove_pointer_t<Type>;
                using Element = std::remove_extent_t<Type>;

                constexpr auto open = not std::ranges::contains(locked, member);
                constexpr auto extent = reflect::annotation_of<game::Extent>(member);
                constexpr auto path = std::define_static_string(Prefix + std::string{std::meta::identifier_of(member)});
                constexpr auto nested = std::define_static_string(std::string{path} + ".");
                const auto offset = base + static_cast<std::size_t>(std::meta::offset_of(member).bytes);
                auto hopped = hops;
                hopped.push_back(offset);

                if constexpr (followed(member)) {
                    found.append_range(collect<Catalog, Target, nested>(hopped));
                } else if constexpr (open and std::is_class_v<Type>) {
                    found.append_range(collect<Catalog, Type, nested>(hops, offset));
                } else if constexpr (open and (extent.has_value() or Scalar<Element>)) {
                    using Leaf = std::conditional_t<extent.has_value(), Target, Element>;
                    constexpr auto count = extent ? extent->count : std::max(std::extent_v<Type>, 1uz);
                    constexpr auto group = Catalog::group(path, std::same_as<Leaf, game::XModel*>);

                    for (const auto index : std::views::iota(0uz, count)) {
                        const auto axis = std::is_array_v<Type> ? std::string{'_', axes.at(index)} : "";

                        found.push_back({
                            .path = std::define_static_string(path + (extent ? "_" + decimal(index) : axis)),
                            .group = group,
                            .hops = std::define_static_array(extent ? hopped : hops),
                            .offset = (extent ? 0uz : offset) + index * sizeof(Leaf),
                            .read = read<Leaf>,
                            .write = write<Leaf>,
                            .scaled = scaled<Leaf>,
                            .control = widget<Leaf>,
                        });
                    }
                }
            }

            return found;
        }

        template<typename Catalog, typename Root = Catalog::Root>
        constexpr auto fields = [] consteval {
            std::array<Field, collect<Catalog, Root>().size()> table{};
            std::ranges::copy(collect<Catalog, Root>(), table.begin());

            return table;
        }();

        auto factor = (factors | index_of(1.0)).value();
        Guarded<std::map<std::pair<const void*, std::string>, std::vector<Value>>> stocks{};

        [[nodiscard]] std::string named_after(const auto* const root) {
            return localize::displayed(localize::text(root->sz_display_name)).value_or(root->name);
        }

        template<typename Catalog, typename Base>
        void place(
            std::vector<Cell>& cells,
            const Base& base,
            const std::string_view prefix,
            const std::string_view title,
            const std::optional<Combo> combo
        ) {
            for (const auto& field : fields<Catalog, Base>) {
                if (const auto found = memory::follow(memory::Address{&base}, field.hops)) {
                    cells.push_back({
                        .key = formatted("{}{}", prefix, field.path),
                        .field = &field,
                        .title = title,
                        .group = combo ? Group{*combo} : Group{field.group},
                        .address = *found + field.offset,
                    });
                }
            }
        }

        template<typename Self, typename R>
        struct Catalog {
            using Root = R;

            [[nodiscard]] static std::vector<Cell> layout(const Root& root) {
                std::vector<Cell> cells{};
                place<Self>(cells, root, "", {}, {});

                if constexpr (requires { Self::overrides(root); }) {
                    cells.append_range(Self::overrides(root));
                }

                stocks.with([&](auto& cached) {
                    const auto current = cells | std::views::transform([](const Cell& cell) {
                        return cell.field->read(cell);
                    });
                    const auto [stock, _] = cached.try_emplace({&root, root.name}, std::from_range, current);

                    for (auto&& [cell, original] : std::views::zip(cells, stock->second)) {
                        cell.original = original;
                    }
                });

                return cells;
            }

            [[nodiscard]] static std::optional<const Value&> edited(
                const Settings& all,
                const std::string_view name,
                const std::string_view key
            ) {
                return lookup(all.*Self::edits, name).and_then([key](const Settings::Edits& edits) {
                    return lookup(edits, key);
                });
            }

            [[nodiscard]] static std::optional<Root*> named(const std::string_view name) {
                return Self::loaded() | find(name, &Root::name);
            }

            static void apply(std::ranges::input_range auto&& roots) {
                const auto& [all] = settings();
                auto remodelled = false;

                const auto touched = [&all](const Root* const root) {
                    return (all.*Self::edits).contains(root->name) or stocks.with([root](const auto& cached) {
                        return cached.contains({root, root->name});
                    });
                };

                for (auto* const root : roots | std::views::filter(touched)) {
                    for (const auto& cell : layout(*root)) {
                        const auto edit = edited(all, root->name, cell.key);

                        remodelled |= cell.field->write(cell, edit.value_or(cell.original));
                    }
                }

                if (remodelled) {
                    weapon::rebuild_view_model();
                }
            }

            static void revise(const std::string& name, const std::invocable<Settings::Edits&> auto& change) {
                edit_settings([&](Settings& all) {
                    auto& assets = all.*Self::edits;
                    auto& edits = assets[name];
                    change(edits);

                    if (edits.empty()) {
                        assets.erase(name);
                    }
                });

                gsc::post([name] {
                    apply(named(name));
                });
            }

            static void reset() {
                for (const auto& [name, _] : (*settings()).*Self::edits) {
                    revise(name, [](Settings::Edits& edits) {
                        edits.clear();
                    });
                }
            }

            [[nodiscard]] static std::vector<gui::menu::Row> group_rows(
                const std::string& name,
                const Group group,
                const std::string& title
            ) {
                auto members = named(name)
                    .transform([](const Root* const root) {
                        return layout(*root);
                    })
                    .value_or(std::vector<Cell>{});

                std::erase_if(members, [&group](const Cell& cell) {
                    return cell.group != group or cell.original == Value{std::string{}};
                });

                std::vector<gui::menu::Row> rows{};

                if (std::ranges::any_of(members, [](const Cell& cell) {
                    return cell.field->scaled(cell, 1.0).has_value();
                })) {
                    rows.emplace_back(
                        "Scale",
                        gui::menu::Choice{
                            .index = gui::menu::bound(factor),
                            .options = factors
                                | std::views::transform([](const double scale) {
                                    return formatted("{}x", scale);
                                })
                                | std::ranges::to<std::vector>(),
                            .action = gui::menu::Action{[name, members, title] {
                                const auto scale = factors[factor];

                                revise(name, [&](Settings::Edits& edits) {
                                    for (const auto& cell : members) {
                                        if (const auto next = cell.field->scaled(cell, scale)) {
                                            assign_or_erase(edits, cell.key, *next, cell.original);
                                        }
                                    }
                                });

                                menu::toast(formatted("{} Scaled to {}x", title, scale));
                            }},
                        }
                    );
                }

                rows.emplace_back("Reset", gui::menu::Action{[name, members, title] {
                    revise(name, [&members](Settings::Edits& edits) {
                        for (const auto& cell : members) {
                            edits.erase(cell.key);
                        }
                    });

                    menu::toast(formatted("{} Reset", title));
                }});

                rows.append_range(members | std::views::transform([&name](const Cell& cell) {
                    const gui::menu::Bound<Value> value{
                        .get = [name, key = cell.key, original = cell.original] {
                            return edited(*settings(), name, key).value_or(original);
                        },
                        .set = [name, key = cell.key, original = cell.original](const Value& next) {
                            revise(name, [&](Settings::Edits& edits) {
                                assign_or_erase(edits, key, next, original);
                            });
                        },
                    };

                    return gui::menu::Row{label(cell), cell.field->control(value, cell)};
                }));

                return rows;
            }

            template<typename G>
            [[nodiscard]] static std::vector<gui::menu::Row> group_list(
                const Root& root,
                const std::invocable<G> auto& title_of
            ) {
                const std::string name{root.name};
                const auto& [all] = settings();
                std::map<G, std::size_t> counts{};

                for (const auto& cell : layout(root)) {
                    if (const auto* const group = std::get_if<G>(&cell.group)) {
                        counts[*group] += edited(all, name, cell.key) ? 1uz : 0uz;
                    }
                }

                return counts
                    | std::views::transform([&](const std::pair<const G, std::size_t>& entry) {
                        const auto& [group, changed] = entry;
                        const std::string title{title_of(group)};

                        return gui::menu::Row{
                            changed == 0uz ? title : formatted("{} ({})", title, changed),
                            gui::menu::Submenu{[name, group, title] {
                                return gui::menu::Page{title, group_rows(name, group, title)};
                            }},
                        };
                    })
                    | std::ranges::to<std::vector>();
            }

            [[nodiscard]] static gui::menu::Page asset_page(const Root* const root) {
                const std::string name{root->name};
                const auto title = named_after(root);

                auto rows = group_list<std::size_t>(*root, [](const std::size_t group) {
                    return captioned(Self::groups[group]);
                });

                rows.append_range(Self::extras(*root));

                rows.emplace_back(formatted("Reset {}", Self::noun), gui::menu::Action{[name, title] {
                    revise(name, [](Settings::Edits& edits) {
                        edits.clear();
                    });

                    menu::toast(formatted("{} Reset", title));
                }});

                return {title, std::move(rows)};
            }

            [[nodiscard]] static std::vector<gui::menu::Row> listing(const std::predicate<Root*> auto& keep) {
                const auto roots = Self::loaded() | std::views::filter(keep) | std::ranges::to<std::vector>();
                const auto names = roots | std::views::transform(named_after<Root>) | std::ranges::to<std::vector>();

                auto rows = std::views::zip(roots, names)
                    | std::views::transform([&names](const auto& entry) {
                        const auto& [root, shown] = entry;
                        const std::string name{root->name};

                        return gui::menu::submenu(
                            std::ranges::count(names, shown) == 1 ? shown : name,
                            std::bind_front(named, name),
                            asset_page,
                            unloaded
                        );
                    })
                    | std::ranges::to<std::vector>();

                std::ranges::sort(rows, {}, &gui::menu::Row::label);

                return rows;
            }

            [[nodiscard]] static std::vector<gui::menu::Row> browser_rows() {
                return reflect::enumerators<typename Self::Category>
                    | std::views::filter([roots = Self::loaded()](const auto category) {
                        return std::ranges::contains(roots, category, Self::category);
                    })
                    | std::views::transform([](const auto category) {
                        return gui::menu::submenu(captioned(reflect::enum_name(category).value()), [category] {
                            return listing([category](const Root* const root) {
                                return std::invoke(Self::category, root) == category;
                            });
                        });
                    })
                    | std::ranges::to<std::vector>();
            }

            [[nodiscard]] static std::vector<gui::menu::Row> edited_rows() {
                return listing([all = settings()](const Root* const root) {
                    return ((*all).*Self::edits).contains(root->name);
                });
            }
        };

        struct Attachments : Catalog<Attachments, game::WeaponAttachment> {
            using Category = game::AttachmentType;

            static constexpr std::string_view noun{"Attachment"};
            static constexpr auto edits = &Settings::attachment_edits;

            static constexpr auto groups = std::define_static_array(std::views::concat(
                std::array{std::define_static_string("scales"), std::define_static_string("models")},
                reflect::fields<Root>
                    | std::views::filter(followed)
                    | std::views::transform([](const std::meta::info hop) {
                        return std::define_static_string(std::meta::identifier_of(hop));
                    })
            ));

            [[nodiscard]] static consteval std::size_t group(const std::string_view path, const bool model) {
                return (groups | index_of(model ? "models" : path.substr(0uz, path.find('.')))).value_or(0uz);
            }

            static constexpr auto category = &Root::type;

            [[nodiscard]] static std::set<Root*> loaded() {
                return weapon::definitions()
                    | std::views::transform([](const auto* const weapon) {
                        return weapon::attachments_of(*weapon);
                    })
                    | std::views::join
                    | std::ranges::to<std::set>();
            }

            [[nodiscard]] static std::vector<gui::menu::Row> extras(const Root& attachment) {
                const auto users = std::ranges::count_if(weapon::definitions(), [&attachment](const auto* const user) {
                    return std::ranges::contains(weapon::attachments_of(*user), &attachment);
                });

                return {{"Used By", gui::menu::Readout{[shown = formatted("{} Weapons", users)] {
                    return shown;
                }}}};
            }
        };

        struct Weapons : Catalog<Weapons, game::WeaponCompleteDef> {
            using Category = game::WeapClass;

            static constexpr std::string_view noun{"Weapon"};
            static constexpr auto edits = &Settings::weapon_edits;

            static constexpr auto groups = std::to_array<std::string_view>({
                "general",
                "models",
                "damage",
                "firing",
                "ammo",
                "timers",
                "akimbo",
                "aiming",
                "spread",
                "recoil",
                "sway",
                "view_model",
                "mobility",
                "melee",
                "explosives",
                "projectile",
                "aim_assist",
                "hud",
                "turret",
            });

            [[nodiscard]] static consteval std::size_t group(const std::string_view path, const bool model) {
                const auto rule = std::ranges::find_if(rules, [path](const auto& entry) {
                    return mentions(path, entry.second);
                });
                const auto section = model ? "models" : rule != rules.end() ? rule->first : "general";

                return (groups | index_of(section)).value();
            }

            [[nodiscard]] static Category category(const Root* const weapon) {
                return weapon->weap_def->weap_class;
            }

            static constexpr auto loaded = weapon::definitions;

            [[nodiscard]] static std::vector<Cell> overrides(const Root& weapon) {
                std::vector<Cell> cells{};
                const std::span anims{weapon.anim_overrides, weapon.num_anim_overrides};
                const std::span reloads{weapon.reload_overrides, weapon.num_reload_state_timer_overrides};

                for (const auto& [row, entry] : anims | std::views::enumerate) {
                    place<Weapons>(
                        cells,
                        entry,
                        formatted("anim_overrides.{}.", row),
                        reflect::enum_name(game::WeapAnimFiles{static_cast<int>(entry.anim_tree_type)}).value(),
                        Combo{entry.attachment1, entry.attachment2}
                    );
                }

                for (const auto& [row, entry] : reloads | std::views::enumerate) {
                    place<Weapons>(
                        cells,
                        entry,
                        formatted("reload_overrides.{}.", row),
                        "alt",
                        Combo{static_cast<std::uint16_t>(entry.attachment), std::uint16_t{}}
                    );
                }

                return cells;
            }

            [[nodiscard]] static gui::menu::Page overrides_page(const Root* const weapon) {
                auto rows = group_list<Combo>(*weapon, [weapon](const Combo combo) {
                    return combo
                        | std::views::transform(std::bind_front(weapon::fitted, std::cref(*weapon)))
                        | std::views::join
                        | std::views::transform(named_after<game::WeaponAttachment>)
                        | joined(" + ");
                });

                std::ranges::sort(rows, {}, &gui::menu::Row::label);

                return {"Attachment Overrides", std::move(rows)};
            }

            [[nodiscard]] static std::vector<gui::menu::Row> extras(const Root& weapon) {
                const auto current = std::bind_front(named, std::string{weapon.name});

                std::vector<gui::menu::Row> rows{
                    gui::menu::submenu("Attachments", [current] {
                        return Attachments::listing([found = current()](const auto* const attachment) {
                            return found and std::ranges::contains(weapon::attachments_of(**found), attachment);
                        });
                    }),
                };

                if (not overrides(weapon).empty()) {
                    rows.push_back(gui::menu::submenu("Attachment Overrides", current, overrides_page, unloaded));
                }

                return rows;
            }
        };

        template<typename... Catalogs>
        [[nodiscard]] std::vector<gui::menu::Row> catalog_rows() {
            const auto held = [] {
                return weapon::held().transform([](const game::Weapon weapon) {
                    return &weapon::definition(weapon);
                });
            };

            std::vector<gui::menu::Row> rows{
                gui::menu::submenu("Held Weapon", held, Weapons::asset_page, weapon::missing),
            };

            (rows.push_back(gui::menu::submenu(formatted("All {}s", Catalogs::noun), Catalogs::browser_rows)), ...);
            (rows.push_back(gui::menu::submenu(formatted("Edited {}s", Catalogs::noun), Catalogs::edited_rows)), ...);

            rows.emplace_back("Reset Everything", gui::menu::Action{[] {
                (Catalogs::reset(), ...);
                menu::toast("Everything Reset");
            }});

            return rows;
        }

        struct WeaponEditor : Component<WeaponEditor> {
            struct Hooks {
                static void bg_setup_weapon_index(const auto next, const std::uint32_t index, auto) {
                    next();

                    const auto* const weapon = weapon::definitions()[index - 1uz];

                    Weapons::apply(std::array{weapon});
                    Attachments::apply(weapon::attachments_of(*weapon));
                }
            };
        };
    }

    std::vector<gui::menu::Row> weapon_editor::rows() {
        return catalog_rows<Weapons, Attachments>();
    }
}
