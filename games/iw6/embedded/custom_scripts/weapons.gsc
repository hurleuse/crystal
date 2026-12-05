request_weapon(fate, weapon, ammo) {
    current = self getcurrentweapon();

    if (fate == "take") {
        self takeweapon(current);
    }

    if (fate == "drop") {
        self dropitem(current);
    }

    if (isdefined(weapon)) {
        self maps\mp\_utility::_giveweapon(weapon);

        if (isdefined(ammo)) {
            self setweaponammoclip(weapon, ammo["clip"], "right");
            self setweaponammoclip(weapon, ammo["left_clip"], "left");
            self setweaponammostock(weapon, ammo["stock"]);
        }

        self switchtoweaponimmediate(weapon);
    }
}

grab_knife() {
    foreach (trigger in getentarray("dropped_knife", "targetname")) {
        trigger notify("trigger", self);
    }
}

weapon_pickup(weapon, ammo) {
    if (isdefined(self.bound_pickup)) {
        self.bound_pickup delete();
    }

    suspended = 1;
    dual_wield = 4;
    flags = suspended + (issubstr(weapon, "_akimbo") ? dual_wield : 0);

    item = spawn("weapon_" + weapon, self geteye(), flags);
    if (isdefined(ammo)) {
        item itemweaponsetammo(ammo["clip"], ammo["stock"], ammo["left_clip"]);
    } else {
        item itemweaponsetammo(weaponclipsize(weapon), weaponstartammo(weapon));
    }
    item stop_drawing();
    item thread maps\mp\gametypes\_weapons::watchpickup();
    item thread follow(self);

    foreach (player in level.players) {
        if (player != self) {
            item disableplayeruse(player);
        }
    }

    self.bound_pickup = item;
}

follow(player) {
    self endon("death");

    for (;;) {
        self.origin = player geteye();
        wait 0.05;
    }
}
