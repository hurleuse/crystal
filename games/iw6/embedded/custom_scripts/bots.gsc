spawn_bot(side) {
    if (isdefined(level.bot_funcs)) {
        [[level.bot_funcs["bots_spawn"]]](1, team_for(side));
    }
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
