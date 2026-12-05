init() {
    level thread watch_connections();
}

watch_connections() {
    for (;;) {
        level waittill("connected", player);
        player thread stop_use_waiter_on_spawn();
    }
}

stop_use_waiter_on_spawn() {
    self endon("disconnect");

    for (;;) {
        self waittill("spawned_player");
        // Let maps\mp\killstreaks\_killstreaks::onplayerspawned start its waiter first.
        waittillframeend;

        if (killstreak_settings()["disable_use_waiter"]) {
            self notify("killstreakUseWaiter");
        }
    }
}

apply_use_waiters() {
    disabled = killstreak_settings()["disable_use_waiter"];

    foreach (player in level.players) {
        if (disabled) {
            player notify("killstreakUseWaiter");
        } else if (isalive(player)) {
            player thread maps\mp\killstreaks\_killstreaks::killstreakusewaiter();
        }
    }
}

fill_killstreaks() {
    foreach (streak in self.killstreaks) {
        self thread maps\mp\killstreaks\_killstreaks::givekillstreak(streak, true, false);
    }

    self set_kill_count(self maps\mp\killstreaks\_killstreaks::getmaxstreakcost());
}

give_killstreak(streak) {
    self maps\mp\killstreaks\_killstreaks::givekillstreak(streak, false, false, self);
}

set_kill_count(count) {
    max_cost = self maps\mp\killstreaks\_killstreaks::getmaxstreakcost();

    if (self.streaktype != "specialist" && max_cost > 0) {
        count %= max_cost;
    }

    self.earnedstreaklevel = 0;

    foreach (streak in self.killstreaks) {
        cost = self maps\mp\killstreaks\_killstreaks::getstreakcost(streak);

        if (cost <= count) {
            self.earnedstreaklevel = cost;
        }
    }

    self maps\mp\killstreaks\_killstreaks::setadrenaline(count);
    self maps\mp\killstreaks\_killstreaks::setstreakcounttonext();
    self maps\mp\killstreaks\_killstreaks::updatestreakslots();
}
