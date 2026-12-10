spawn_bot(side) {
    if (isdefined(level.bot_funcs)) {
        team = team_for(side);
        before_think = team == "autoassign" ? undefined : ::use_team_profile;
        [[level.bot_funcs["bots_spawn"]]](1, team, before_think);
    }
}

use_team_profile() {
    self assign_bot_profile(self.bot_team);
    self.addtoteam = undefined;
}

team_for(side) {
    other["allies"] = "axis";
    other["axis"] = "allies";

    foreach (player in level.players) {
        if (player ishost() && isdefined(other[player.sessionteam])) {
            return side == "friendly" ? player.sessionteam : other[player.sessionteam];
        }
    }

    return "autoassign";
}
