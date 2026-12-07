#include maps\mp\_utility;

init() {
    replace_function(maps\mp\gametypes\_menus::watchforclasschange, ::watch_for_class_change);
}

watch_for_class_change() {
    self endon("disconnect");
    level endon("game_ended");

    for (;;) {
        self waittill("luinotifyserver", channel, choice);

        if (channel != "class_select") {
            continue;
        }

        callback = "" + choice == "callback";

        if (!callback && !isai(self) && !issubstr(self.name, "tcBot")) {
            self setclientomnvar("ui_loadout_selected", choice);
        }

        if (!can_pick_class()) {
            continue;
        }

        if (callback) {
            self maps\mp\gametypes\_menus::menuclass("callback");
        } else if (isbot(self)) {
            self.pers["class"] = choice;
            self.class = choice;
        } else if (isdefined(self.pers["class"])) {
            self equip_class(choice);
        }
    }
}

can_pick_class() {
    return !(isdefined(self.waitingtoselectclass) && self.waitingtoselectclass) && allowclasschoice() && !showfakeloadout();
}

equip_next_class(slots) {
    if (!can_pick_class() || !isdefined(self.pers["class"])) {
        return;
    }

    slot = slots[0];

    for (index = 0; index + 1 < slots.size; index++) {
        if (self.pers["class"] == maps\mp\gametypes\_menus::getclasschoice(slots[index] + 1)) {
            slot = slots[index + 1];
            break;
        }
    }

    self equip_class(slot);
}

equip_class(slot) {
    self change_class(maps\mp\gametypes\_menus::getclasschoice(slot + 1));
}

change_class(class) {
    self.pers["class"] = class;
    self.class = class;

    if (!isalive(self)) {
        return;
    }

    if (self isusingremote()) {
        self iprintlnbold(game["strings"]["change_class"]);
        return;
    }

    self maps\mp\gametypes\_class::setclass(class);
    self.tag_stowed_back = undefined;
    self.tag_stowed_hip = undefined;
    kill_count = self.adrenaline;
    self maps\mp\gametypes\_class::giveloadout(self.pers["team"], class);
    self setclientomnvar("ui_loadout_selected", self.class_num);
    self custom_scripts\killstreaks::set_kill_count(kill_count);

    if (self.streaktype == "specialist") {
        self maps\mp\killstreaks\_killstreaks::updatespecialistkillstreaks();
    } else {
        self thread maps\mp\killstreaks\_killstreaks::giveownedkillstreakitem(true);
    }

    self verify_loadout();
}

verify_loadout() {
    if (!isdefined(self.class) || !isdefined(self.class_num) || !issubstr(self.class, "custom")) {
        return;
    }

    held = [];

    foreach (weapon in self getweaponslistall()) {
        held[getbaseweaponname(weapon)] = true;
    }

    missing = [];

    for (slot = 0; slot < 2; slot++) {
        expected = self getcacplayerdata("loadouts", self.class_num, "weaponSetups", slot, "weapon");

        if (isdefined(expected) && expected != "none" && expected != "iw6_knifeonly" && !isdefined(held[expected])) {
            missing[slot] = expected;
        }
    }

    if (missing.size > 0) {
        self report_missing_weapons(missing[0], missing[1]);
    }
}
