#pragma once

#include <array>
#include <string>
#include <string_view>

#include "game/localize.hpp"
#include "game/string_table.hpp"

namespace crystal::killstreak {
    struct Package {
        const char* title;
        const char* ref;
        const char* field;
        std::array<std::string_view, 12> streaks;
    };

    inline constexpr string_table::Keyed names{
        .table = "mp/killstreakTable.csv",
        .key = 1,
    };
    inline constexpr auto name_column = 2;

    inline constexpr auto packages = std::to_array<Package>({
        {
            .title = "Assault",
            .ref = "streaktype_assault",
            .field = "assaultStreaks",
            .streaks = {
                "uplink",
                "ims",
                "guard_dog",
                "sentry",
                "drone_hive",
                "helicopter",
                "ball_drone_backup",
                "vanguard",
                "airdrop_juggernaut_maniac",
                "airdrop_juggernaut",
                "heli_pilot",
                "odin_assault",
            },
        },
        {
            .title = "Support",
            .ref = "streaktype_support",
            .field = "supportStreaks",
            .streaks = {
                "uplink_support",
                "deployable_ammo",
                "deployable_vest",
                "aa_launcher",
                "ball_drone_radar",
                "recon_agent",
                "jammer",
                "air_superiority",
                "heli_sniper",
                "uav_3dping",
                "airdrop_juggernaut_recon",
                "odin_support",
            },
        },
    });

    [[nodiscard]] inline std::string label(const std::string_view streak) {
        return std::string{localize::text(string_table::value(names, streak, name_column).value_or(""))};
    }
}
