init() {
    level thread restore_players();
}

restore_players() {
    for (;;) {
        level waittill("connected", player);
        team = player restore_connected_profile();
        if (level.teambased) {
            player.addtoteam = team;
        }
    }
}

change_team(team) {
    if (isbot(self)) {
        self.bot_team = team;
    }

    self notify("luinotifyserver", "team_select", team == "axis" ? 0 : 1);

    if (isbot(self)) {
        wait 0.05;
        self notify("luinotifyserver", "class_select", self.bot_class);
    }
}
