init() {
    if (level.teambased) {
        level thread restore_teams();
    }
}

restore_teams() {
    for (;;) {
        level waittill("connected", player);
        player.addtoteam = player saved_team();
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
