save_state() {
    record_loadout(self.class);
    record_kill_count(self.adrenaline);
    held = self getcurrentweapon();
    record_held(held);

    foreach (weapon in self getweaponslistall()) {
        type = weaponinventorytype(weapon);

        if (weapon == held || type == "primary" || type == "offhand" || type == "altmode") {
            record_weapons(
                weapon,
                self getweaponammoclip(weapon, "right"),
                self getweaponammoclip(weapon, "left"),
                self getweaponammostock(weapon)
            );
        }
    }

    foreach (crate in getentarray("care_package", "targetname")) {
        if (isdefined(crate.droptype)
            && isdefined(crate.cratetype)
            && !truthy(crate.droppingtoground)
            && !isdefined(crate getlinkedparent())) {
            record_crates(crate.droptype, crate.cratetype, crate.origin, crate.angles);
        }
    }

    foreach (killstreak in self placed_killstreaks()) {
        if (!isdefined(killstreak.carriedby)) {
            record_killstreaks(killstreak_name(killstreak), killstreak.origin, killstreak.angles);
        }
    }

    carried = self carried_killstreak();

    if (isdefined(carried)) {
        record_carried(carried);
    }

    foreach (item in self planted_equipment()) {
        parent = item getlinkedparent();

        if (!isdefined(parent) || !(isplayer(parent) || isai(parent))) {
            record_equipment(isdefined(item.weapon_name) ? item.weapon_name : "trophy_mp", item.origin, item.angles);
        }
    }

    if (bomb_in_play()) {
        bomb = level.sdbomb;

        if (!isdefined(bomb.carrier)) {
            record_bomb(bomb.visuals[0].origin, bomb.visuals[0].angles);
        } else if (bomb.carrier == self) {
            record_bomb();
        }
    }
}

load_state(state, pickups) {
    self notify("game_state_loading");
    self endon("game_state_loading");
    self endon("death");
    self endon("disconnect");

    if (truthy(self.iscarrying)) {
        self notify("force_cancel_placement");
        wait 0.05;
    }

    common_scripts\utility::noself_array_call(self placed_killstreaks(), ::remove_killstreak);
    self.imslist = [];
    self maps\mp\gametypes\_weapons::delete_all_grenades();
    delete_all(self planted_equipment());

    foreach (entity in getentarray()) {
        if (isdefined(entity.classname) && getsubstr(entity.classname, 0, 7) == "weapon_") {
            entity delete();
        }
    }

    common_scripts\utility::array_call(getentarray("care_package", "targetname"), maps\mp\killstreaks\_airdrop::deletecrate);

    held = self restore_loadout(state);
    self custom_scripts\killstreaks::set_kill_count(state["kill_count"]);

    while (self getcurrentweapon() != held) {
        wait 0.05;
    }

    self restore_active_weapon();

    common_scripts\utility::noself_array_call(pickups, ::restore_pickup);

    foreach (saved in state["crates"]) {
        self restore_crate(saved["drop_type"], saved["crate_type"], saved["location"]);
    }

    foreach (saved in state["killstreaks"]) {
        self restore_killstreak(saved["name"], saved["location"]);
    }

    foreach (saved in state["equipment"]) {
        self restore_equipment(saved["name"], saved["location"]);
    }

    if (isdefined(state["bomb"]) && bomb_in_play()) {
        self restore_bomb(state["bomb"]["dropped"]);
    }

    if (isdefined(state["carried"])) {
        self restore_carried(state["carried"]);
    }
}

truthy(value) {
    return isdefined(value) && value;
}

owns(entity) {
    return isdefined(entity) && isdefined(entity.owner) && entity.owner == self;
}

bomb_in_play() {
    return isdefined(level.sdbomb) && !truthy(level.bombplanted);
}

placed_killstreaks() {
    lists = [level.turrets, level.placedims, level.uplinks];

    if (isdefined(level.deployable_box)) {
        lists = common_scripts\utility::array_combine(lists, level.deployable_box);
    }

    placed = [];

    foreach (list in lists) {
        foreach (entity in list) {
            if (self owns(entity)) {
                placed[placed.size] = entity;
            }
        }
    }

    return placed;
}

killstreak_name(killstreak) {
    foreach (name in [killstreak.sentrytype, killstreak.imstype, killstreak.boxtype]) {
        if (isdefined(name)) {
            return name;
        }
    }

    return killstreak.config.streakname;
}

killstreak_kind(name) {
    tables = [];
    tables["sentry"] = level.sentrysettings;
    tables["ims"] = level.imssettings;
    tables["box"] = level.boxsettings;
    tables["placeable"] = level.placeableconfigs;

    foreach (kind, table in tables) {
        if (isdefined(table) && isdefined(table[name])) {
            return kind;
        }
    }

    return "unknown";
}

carried_killstreak() {
    if (isdefined(level.boxsettings)) {
        foreach (type in getarraykeys(level.boxsettings)) {
            if (self getcurrentweapon() == level.boxsettings[type].weaponinfo) {
                return type;
            }
        }
    }

    foreach (entity in getentarray()) {
        if (isdefined(entity.carriedby) && entity.carriedby == self) {
            return killstreak_name(entity);
        }
    }

    return undefined;
}

planted_equipment() {
    planted = common_scripts\utility::array_removeundefined(
        common_scripts\utility::array_combine(self.plantedlethalequip, self.plantedtacticalequip)
    );

    foreach (knife in getentarray("grenade", "classname")) {
        if (self owns(knife) && isdefined(knife.knife_trigger)) {
            planted[planted.size] = knife;
        }
    }

    return planted;
}

delete_all(entities) {
    foreach (entity in entities) {
        entity delete();
    }
}

remove_killstreak(killstreak) {
    switch (killstreak_kind(killstreak_name(killstreak))) {
        case "sentry":
            killstreak maps\mp\killstreaks\_autosentry::sentry_setinactive();
            killstreak setsentryowner(undefined);
            killstreak setturretminimapvisible(false);
            delete_all([killstreak.ownertrigger, killstreak.killcament]);
            break;
        case "ims":
            killstreak maps\mp\killstreaks\_ims::removefromimslist();
            killstreak maps\mp\killstreaks\_ims::ims_setinactive();

            foreach (objective in [killstreak.objidfriendly, killstreak.objidenemy]) {
                maps\mp\_utility::_objective_delete(objective);
            }

            break;
        case "box":
            killstreak maps\mp\killstreaks\_deployablebox::box_setinactive();
            killstreak maps\mp\killstreaks\_deployablebox::removeboxfromlevelarray();
            break;
        default:
            killstreak maps\mp\killstreaks\_placeable::deactivate(killstreak.config.streakname);
            killstreak maps\mp\killstreaks\_uplink::stopuplink();
            break;
    }

    killstreak notify("deleting");
    killstreak delete();
}

restore_loadout(state) {
    if (self.class != state["loadout"]) {
        self custom_scripts\class_change::change_class(state["loadout"]);
    }

    foreach (weapon in self getweaponslistprimaries()) {
        self takeweapon(weapon);
    }

    foreach (held in state["weapons"]) {
        if (!self hasweapon(held["weapon"]) && weaponinventorytype(held["weapon"]) != "altmode") {
            self maps\mp\_utility::_giveweapon(held["weapon"]);
        }
    }

    foreach (held in state["weapons"]) {
        ammo = held["ammo"];
        self setweaponammoclip(held["weapon"], ammo["clip"], "right");
        self setweaponammoclip(held["weapon"], ammo["left_clip"], "left");
        self setweaponammostock(held["weapon"], ammo["stock"]);
    }

    held = state["held"];

    if (!registered_weapon(held)) {
        held = self getweaponslistprimaries()[0];
    } else if (!self hasweapon(held)) {
        self maps\mp\_utility::_giveweapon(held);
    }

    self switchtoweaponimmediate(held);

    return held;
}

restore_pickup(pickup) {
    item = spawn("weapon_" + pickup["weapon"], pickup["location"]["origin"], 1);
    item.angles = pickup["location"]["angles"];

    foreach (index, ammo in pickup["ammo"]) {
        item itemweaponsetammo(ammo["clip"], ammo["stock"], ammo["left_clip"], index);
    }

    item.targetname = "dropped_weapon";
    item thread maps\mp\gametypes\_weapons::watchpickup();
}

restore_crate(drop_type, crate_type, location) {
    origin = location["origin"];
    crate = self maps\mp\killstreaks\_airdrop::createairdropcrate(self, drop_type, crate_type, origin, origin);

    foreach (model in [crate, crate.friendlymodel, crate.enemymodel]) {
        model.angles = location["angles"];
    }

    crate.droppingtoground = false;
    crate thread [[ level.cratetypes[drop_type][crate_type].func ]](drop_type);
    level thread maps\mp\killstreaks\_airdrop::droptimeout(crate, self, crate_type);
}

restore_killstreak(name, location) {
    origin = location["origin"];
    angles = location["angles"];

    switch (killstreak_kind(name)) {
        case "sentry":
            sentry = maps\mp\killstreaks\_autosentry::createsentryforplayer(name, self);
            sentry.origin = origin;
            sentry.angles = angles;
            sentry.shouldsplash = false;
            sentry.carriedby = self;
            sentry maps\mp\killstreaks\_autosentry::sentry_setplaced();
            break;
        case "ims":
            ims = maps\mp\killstreaks\_ims::createimsforplayer(name, self);
            ims.origin = origin;
            ims.angles = angles;
            ims thread maps\mp\killstreaks\_ims::ims_setplaced();
            break;
        case "box":
            box = maps\mp\killstreaks\_deployablebox::createboxforplayer(name, origin + (0, 0, 1), self);
            box.angles = angles;
            box setotherent(self);
            box maps\mp\killstreaks\_deployablebox::box_setactive();
            break;
        case "placeable":
            placeable = self maps\mp\killstreaks\_placeable::createplaceable(name);
            placeable.placementorigin = origin;
            placeable.carriedobj = spawn("script_origin", origin);
            placeable.carriedobj.angles = angles;
            placeable thread maps\mp\killstreaks\_placeable::onplaced(name);
            break;
    }
}

restore_carried(name) {
    switch (killstreak_kind(name)) {
        case "sentry":
            self thread maps\mp\killstreaks\_autosentry::givesentry(name);
            self.carriedsentry.shouldsplash = false;
            break;
        case "ims":
            self thread maps\mp\killstreaks\_ims::giveims(name);
            break;
        case "box":
            self thread custom_scripts\killstreaks::give_killstreak(level.boxsettings[name].streakname);
            break;
        case "placeable":
            self thread maps\mp\killstreaks\_placeable::giveplaceable(name);
            break;
    }
}

restore_equipment(name, location) {
    origin = location["origin"];
    angles = location["angles"];

    switch (name) {
        case "motion_sensor_mp":
            sensor = level maps\mp\gametypes\_weapons::spawnmotionsensor(origin, self, name, angles);
            sensor maps\mp\gametypes\_weapons::makeexplosiveusable();
            sensor thread maps\mp\gametypes\_weapons::minedamagemonitor();
            break;
        case "trophy_mp":
            self restore_trophy(origin, angles);
            break;
        default:
            self thread restore_grenade(name, origin, angles);
            break;
    }
}

restore_trophy(origin, angles) {
    trophy = spawn("script_model", origin);
    trophy setmodel("mp_trophy_system_iw6");
    trophy thread maps\mp\gametypes\_weapons::createbombsquadmodel("mp_trophy_system_iw6_bombsquad", "tag_origin", self);
    trophy.angles = angles;
    trophy.team = self.team;
    trophy.owner = self;
    trophy.istallforwaterchecks = true;
    trophy.ammo = 2;
    trophy.trigger = spawn("script_origin", origin + anglestoup(angles) * 16);
    trophy.trigger linkto(trophy);
    trophy thread maps\mp\gametypes\_trophy_system::trophydamage(self);
    trophy thread maps\mp\gametypes\_trophy_system::trophywaitfordetonation();
    trophy thread maps\mp\gametypes\_trophy_system::trophyactive(self);
    trophy thread maps\mp\gametypes\_trophy_system::trophydisconnectwaiter(self);
    trophy thread maps\mp\gametypes\_trophy_system::trophyplayerspawnwaiter(self);
    trophy thread maps\mp\gametypes\_trophy_system::trophyuselistener(self);
    trophy setotherent(self);
    trophy maps\mp\gametypes\_weapons::makeexplosivetargetablebyai(true);
    trophy maps\mp\gametypes\_weapons::explosivehandlemovers(undefined, true);
    trophy thread maps\mp\gametypes\_weapons::setclaymoreteamheadicon(self.team, 65);
    self maps\mp\gametypes\_weapons::ontacticalequipmentplanted(trophy);
    trophy scriptmodelplayanim("trophy_system_idle");
    trophy playloopsound("trophy_turret_rotate_lp");
}

restore_grenade(name, origin, angles) {
    toward = issubstr(name, "throwingknife") ? anglestoforward(angles) : anglestoup(angles) * -1;

    self thread maps\mp\gametypes\_weapons::begingrenadetracking();
    grenade = self fire_grenade(name, origin - toward * 8, toward * 1000);
    grenade endon("death");
    grenade waittill("missile_stuck");
    wait 0.05;
    grenade.origin = origin;
    grenade.angles = angles;
}

restore_bomb(dropped) {
    bomb = level.sdbomb;
    carrier = bomb.carrier;

    if (!isdefined(dropped) && isdefined(carrier) && carrier == self) {
        return;
    }

    if (isdefined(carrier)) {
        bomb maps\mp\gametypes\_gameobjects::clearcarrier();
        carrier setclientomnvar("ui_carrying_bomb", false);

        if (isdefined(bomb.ondrop)) {
            bomb [[ bomb.ondrop ]](carrier);
        }
    }

    if (!isdefined(dropped)) {
        bomb maps\mp\gametypes\_gameobjects::setpickedup(self);

        return;
    }

    bomb.trigger unlink();

    foreach (visual in bomb.visuals) {
        visual unlink();
    }

    bomb maps\mp\gametypes\_gameobjects::setposition(dropped["origin"], dropped["angles"]);
}
