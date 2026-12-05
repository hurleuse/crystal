# Killstreaks

`games/iw6/src/components/killstreaks.cpp` adds the Killstreaks menu: Fill Streaks and a page per strike package.
`games/iw6/embedded/custom_scripts/killstreaks.gsc` hands the streaks out through the stock
`maps\mp\killstreaks\_killstreaks::giveKillstreak` (streak, earned, award XP, owner, slot, id).

- **`giveKillstreak` has two paths.** An earned streak is looked up in the class slots 1 to 3 of
  `pers["killstreaks"]`, which hold `self.killstreaks` (the class's streaks, keyed by cost), and that slot is marked
  available; Fill Streaks does this for each class streak. Any other streak is pushed onto the gimme stack the way a
  care package is: slot 0 points at the top, stacked entries start at slot 5, and the one under the top comes up once
  the top is used. On PC without a gamepad the gimme slot is action slot 4 and class slot `n` is action slot `n + 4`.
- **It ends its caller's thread.** `giveKillstreak` runs `endon("joined_team")` and `endon("givingLoadout")`, and an
  `endon` in a called function ends the whole thread. `give_killstreak` is a thread of its own, started by the menu's
  call, and `fill_killstreaks` starts one per streak with `thread`. Award XP is false, so `usedKillstreak` gives no
  XP or challenge progress for a streak from the menu.
- **Strike packages are not in `mp/killstreakTable.csv`.** The table has the reference in column 1, the name key in
  column 2, the kills in 4 and the weapon in 11, but no type. Create-a-Class lists twelve Assault and twelve Support
  streaks in cost order (`Cac.Streaks` in `cacloadoututils.lua`), which the menu copies. `isAssaultKillstreak` and
  `isSupportKillstreak` in `_utility.gsc` also accept `airdrop_assault`, `airdrop_sentry_minigun` and
  `sam_turret`. Specialist streaks are perks (`specialty_*_ks`).
