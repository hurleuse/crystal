#include "components/menu.hpp"
#include "game/command.hpp"
#include "game/dvar.hpp"
#include "game/gsc.hpp"
#include "game/level.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        using Game = Settings::Game;

        struct Listing {
            const char* caption;
            std::vector<level::Named> (*entries)();
            std::string_view (*current)();
        };

        constexpr auto listings = std::to_array<Listing>({
            {"Map", level::maps, level::map_name},
            {"Game Mode", level::game_types, level::game_type},
        });

        std::array<std::string, listings.size()> chosen{};
        reflect::EnumArray<Settings::Team, std::atomic<std::int32_t>> rounds_won{};
        std::atomic slow_motion_rest{1.0f};

        [[nodiscard]] std::vector<gui::menu::Row> rounds_rows() {
            auto rows = reflect::enumerators<Settings::Team>
                | std::views::transform([](const Settings::Team team) {
                    return gui::menu::Row{
                        formatted("{} Rounds", titled(reflect::enum_name(team).value())),
                        gui::menu::Slider{
                            .value = {
                                .get = [team] {
                                    return static_cast<float>(rounds_won[team].load());
                                },
                                .set = [team](const float value) {
                                    const auto won = static_cast<std::int32_t>(value);
                                    rounds_won[team] = won;
                                    edit_settings([&](Game& game) {
                                        if (auto& saved = game.saved_rounds) {
                                            (*saved)[static_cast<std::size_t>(std::to_underlying(team))] = won;
                                        }
                                    });
                                    gsc::post([team, won] {
                                        gsc::call(gsc::level, "game_settings::set_rounds", team, won);
                                    });
                                },
                            },
                            .range = {0.0f, 10.0f, 1.0f},
                        },
                    };
                })
                | std::ranges::to<std::vector>();

            rows.emplace_back("Save Score", gui::menu::Toggle{{
                .get = [] {
                    return settings<Game>()->saved_rounds.has_value();
                },
                .set = [](const bool saved) {
                    edit_settings([saved](Game& game) {
                        game.saved_rounds.reset();

                        if (saved) {
                            std::ranges::copy(rounds_won, game.saved_rounds.emplace().begin());
                        }
                    });
                },
            }});

            return rows;
        }

        [[nodiscard]] std::vector<gui::menu::Row> change_map_rows() {
            std::vector<gui::menu::Row> rows{};

            for (const auto& [listing, id] : std::views::zip(listings, chosen)) {
                const auto entries = listing.entries();

                if (entries.empty()) {
                    return {};
                }

                const auto current = std::ranges::find(entries, listing.current(), &level::Named::id);
                id = (game::sv_loaded() and current != entries.end() ? *current : entries.front()).id;

                const auto options = entries
                    | std::views::transform([](const level::Named& entry) {
                        return gui::menu::Option{entry.id, entry.label};
                    })
                    | std::ranges::to<std::vector>();

                rows.emplace_back(listing.caption, gui::menu::choice(gui::menu::bound(id), options));
            }

            rows.emplace_back("Change Map", gui::menu::Action{[] {
                game::cbuf_add_text(0, formatted("map {}\n", chosen | joined(" ")).c_str());
            }});

            return rows;
        }

        [[nodiscard]] std::vector<gui::menu::Row> information_rows() {
            return listings
                | std::views::transform([](const Listing& listing) {
                    const auto entries = listing.entries();
                    const std::string id{listing.current()};
                    const auto found = std::ranges::find(entries, id, &level::Named::id);

                    return gui::menu::Row{
                        listing.caption,
                        gui::menu::Readout{[shown = found == entries.end() ? id : found->label] {
                            return shown;
                        }},
                    };
                })
                | std::ranges::to<std::vector>();
        }

        struct GameSettings : Component<GameSettings> {
            struct Hooks {
                static void com_set_slow_motion(const auto next, auto, const float end, auto) {
                    slow_motion_rest = end;
                    next();
                }

                static void sv_end_client_snapshot(const auto next, game::Client* const client, game::Msg* const msg, auto) {
                    next();

                    if (msg->overflowed == 0 and client->header.is_in_killcam == 0) {
                        const auto pad = std::min(settings<Game::Dvars>()->pad_packets, msg->maxsize - msg->cursize);

                        std::ranges::fill_n(msg->data + msg->cursize, pad, std::uint8_t{});
                        msg->cursize += pad;
                    }
                }
            };

            struct Commands {
                static void timescale(const command::Console call) {
                    const auto rate = call.args.size() == 2uz ? from_decimal<float>(call.args[1]) : std::nullopt;

                    if (not rate) {
                        return log::warn("usage: timescale <rate>");
                    }

                    constexpr auto range = reflect::annotation_of<gui::menu::Range>(^^Game::Dvars::timescale).value();
                    const auto clamped = std::clamp(*rate, range.min, range.max);

                    edit_settings([clamped](Game::Dvars& dvars) {
                        dvars.timescale = clamped;
                    });

                    log::info("timescale set to {}", clamped);
                }
            };

            struct Builtins {
                static Game game_settings() {
                    return *settings<Game>();
                }

                static void report_rounds(const Settings::Team team, const std::int32_t won) {
                    rounds_won[team] = won;
                }
            };

            struct Menu {
                static std::vector<gui::menu::Row> game_settings() {
                    auto rows = setting_rows<Game>();
                    level::load_arenas();

                    rows.append_range(std::to_array<gui::menu::Row>({
                        gui::menu::submenu("Rounds", game::sv_loaded, rounds_rows, menu::disconnected),
                        gui::menu::submenu("Change Map", change_map_rows),
                        gui::menu::submenu("Information", game::sv_loaded, information_rows, menu::disconnected),
                    }));

                    return rows;
                }
            };

            static void server_frame() {
                const auto& [dvars] = settings<Game::Dvars>();
                const auto ramping = std::atomic_ref{game::com_slow_motion.get()->enable}.load();

                if (not ramping and slow_motion_rest.load() == 1.0f) {
                    std::atomic_ref{*game::com_code_time_scale.get()}.store(dvars.timescale);
                }

                dvar::keep(dvar::at("g_knockback"), static_cast<float>(dvars.knockback));

                for (const auto* const name : {"sv_zlib_threshold", "sv_hugeSnapshotSize"}) {
                    const auto& limit = dvar::at(name);

                    dvar::keep(limit, dvars.pad_packets > 0 ? limit.domain.integer.max : limit.reset.integer);
                }
            }
        };
    }
}
