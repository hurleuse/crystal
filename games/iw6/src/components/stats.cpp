#include <array>
#include <cstdint>
#include <optional>
#include <ranges>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "core/text.hpp"
#include "game/command.hpp"
#include "game/game.hpp"
#include "game/player_data.hpp"
#include "game/string_table.hpp"
#include "game/structs/assets.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        using enum game::StatsGroup;
        using player_data::standard;
        using Stat = std::pair<player_data::Path, std::int32_t>;

        constexpr auto squad_member_xp = 1230080;
        constexpr string_table::Keyed squad_unlocks{
            .table = "mp/squadunlocktable.csv",
            .key = 3,
        };
        constexpr auto challenge_tiers = 8;
        constexpr auto first_target_column = 9;

        constexpr std::array reserved_stats{
            std::tuple{coop, "extinction_purchase_flags", -1},
            std::tuple{coop, "extinction_tokens", 5000},
            std::tuple{ranked, "prestigeLevel", 10},
        };

        auto challenge(const std::string_view name, const std::int32_t state, const std::int32_t progress) {
            return std::array<Stat, 2>{{
                {standard / ranked / "challengeState" / name, state},
                {standard / ranked / "challengeProgress" / name, progress},
            }};
        }

        void add_challenges(std::vector<Stat>& stats) {
            const auto& source = string_table::find("mp/allchallengestable.csv");

            for (const auto row : string_table::rows(source)) {
                const auto targets = std::views::iota(0, challenge_tiers)
                    | std::views::transform([&source, row](const std::int32_t tier) {
                        return string_table::cell(source, row, first_target_column + tier * 2);
                    })
                    | std::views::transform(from_decimal<std::int32_t>)
                    | std::views::take_while([](const std::optional<std::int32_t> target) {
                        return target.has_value();
                    })
                    | std::ranges::to<std::vector>();

                const auto state = static_cast<std::int32_t>(targets.size()) + 1;
                const auto progress = targets.empty() ? 0 : *targets.back();

                stats.append_range(challenge(string_table::cell(source, row, 0), state, progress) | std::views::as_rvalue);
            }
        }

        void add_squad(std::vector<Stat>& stats) {
            const auto squad = player_data::squad(standard, ranked).value();

            for (const auto index : std::views::iota(0, player_data::ranked_squad_members)) {
                const auto member = squad / index;

                stats.emplace_back(member / "inUse", 1);
                stats.emplace_back(member / "defaultSet", 1);
                stats.emplace_back(member / "squadMemXP", squad_member_xp);

                for (const auto loadout : std::views::iota(0uz, standard.loadouts)) {
                    stats.emplace_back(member / "loadouts" / loadout / "inUse", 2);
                }

                for (const auto unlock : string_table::keys(squad_unlocks)) {
                    if (not unlock.empty()) {
                        stats.emplace_back(member / "challengeState" / unlock, 2);
                    }
                }

                stats.append_range(
                    challenge(formatted("ch_squad_member{}_purchase", index + 1), 2, 1) | std::views::as_rvalue
                );
            }

            const auto private_squad = player_data::squad(standard, private_).value();

            for (const auto index : std::views::iota(0, player_data::private_squad_members)) {
                stats.emplace_back(private_squad / index / "squadMemXP", squad_member_xp);
            }
        }

        struct Stats : Component<Stats> {
            struct Commands {
                static void unlockstats(command::Console) {
                    const auto aliens = standard / coop / "alienPlayerStats";
                    const auto past_titles = standard / common / "pastTitleData";

                    std::vector<Stat> stats{};
                    stats.emplace_back(aliens / "prestige", 25);
                    stats.emplace_back(aliens / "experience", 1845000);
                    stats.emplace_back(aliens / "rank", 31);
                    stats.emplace_back(aliens / "revives", 100);
                    stats.emplace_back(aliens / "kills", 10000);
                    stats.emplace_back(aliens / "escaped", 10);
                    stats.emplace_back(aliens / "headShots", 5);
                    stats.emplace_back(past_titles / "playedmw3", 1);
                    stats.emplace_back(past_titles / "playedblackops2", 1);
                    stats.emplace_back(past_titles / "mw3prestige", 20);
                    stats.emplace_back(past_titles / "blackops2prestige", 11);
                    stats.emplace_back(standard / ranked / "unlockPoints", 5000);
                    stats.emplace_back(standard / ranked / "experience", squad_member_xp);
                    stats.emplace_back(standard / ranked / "prestige", 10);

                    add_squad(stats);
                    add_challenges(stats);

                    for (const auto& [path, value] : stats) {
                        player_data::assign(path, value);
                    }

                    for (const auto& [group, name, value] : reserved_stats) {
                        auto* const data = standard.client(keys::local_client);
                        game::live_storage_player_data_set_reserved_int(data, name, value, nullptr, group);
                    }

                    game::live_storage_stats_write_needed(keys::local_client);
                    log::info("unlocked {} stats", stats.size() + reserved_stats.size());
                }
            };
        };
    }
}
