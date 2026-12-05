#include maps\mp\_utility;

init() {
    replace_function(maps\mp\gametypes\_playerlogic::mayspawn, ::may_spawn);
    level thread reset_stats();
    level thread reset_timer();
    level thread award_match_bonus();

    if (!isdefined(level.customprematchperiod)) {
        level.customprematchperiod = ::skip_prematch;
    }

    if (level.teambased) {
        level thread restore_rounds();
    }
}

may_spawn() {
    return !getgametypenumlives() || self.pers["lives"] > 0 || !gamehasstarted();
}

skip_prematch() {
    level.prematchperiod = 0;
    level.prematchperiodend = 0;
    level.graceperiod = game_settings()["grace_period"];
    level.ingraceperiod = level.graceperiod;
    level.killstreakrounddelay = 0;
    maps\mp\gametypes\_gamelogic::prematchperiod();
}

reset_timer() {
    level endon("game_ended");

    for (;;) {
        reset = game_settings()["timer_reset"];
        setoverridewatchdvar("timelimit", reset["reset_to"] / 60);

        if (isdefined(level.discardtime) && maps\mp\gametypes\_gamelogic::gettimeremaining() <= reset["reset_at"] * 1000) {
            level.discardtime += gettimepassed();
        }

        wait 0.5;
    }
}

award_match_bonus() {
    level waittill("game_ended");

    foreach (player in level.players) {
        player.matchbonus = game_settings()["match_bonus"];
    }
}

reset_stats() {
    for (;;) {
        level waittill("connected", player);

        foreach (stat in ["score", "kills", "deaths", "assists", "cur_kill_streak", "cur_kill_streak_for_nuke"]) {
            player.pers[stat] = 0;
        }

        player.score = 0;
        player.kills = 0;
        player.deaths = 0;
        player.assists = 0;
        player maps\mp\killstreaks\_killstreaks::resetadrenaline();
    }
}

restore_rounds() {
    level endon("game_ended");
    level waittill("prematch_over");

    saved = game_settings()["saved_rounds"];

    foreach (index, team in ["axis", "allies"]) {
        if (isdefined(saved)) {
            set_rounds(team, saved[index]);
        }

        report_rounds(team, game["roundsWon"][team]);
    }
}

set_rounds(team, won) {
    if (!level.teambased) {
        return;
    }

    game["roundsWon"][team] = won;
    game["teamScores"][team] = won;
    game["roundsPlayed"] = game["roundsWon"]["axis"] + game["roundsWon"]["allies"];
    maps\mp\gametypes\_gamescore::updateteamscore(team);
}
