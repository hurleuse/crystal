# Structs

## Client and player structs

`games/iw6/src/game/structs/shared.hpp`, `server.hpp` and `client.hpp` hold the player, entity, server and cgame structs
with their sub-structures. They started as the Xbox types and were corrected against PC; each one carries a
`static_assert` on its size and last member, and the same layouts are in `types.h` of the `iw6` dump under the engine
names (`playerState_s`, `gentity_s`, `cg_s`).

| Global | Address | Type |
| --- | --- | --- |
| `g_entities` | `0x1443DFFA0` | `gentity_s[2048]`, 752 bytes each |
| `level` | `0x1445AD6E0` | `level_locals_t`; `level.clients` is `gclient_s[18]`, 14952 bytes each |
| `level_bgs` | `0x1445582E0` | `bgs_t` |
| `svs` | `0x1463D8280` | `serverStatic_t`; `svs.clients` is inline at `0x1465E0110`, 537968 bytes each |
| `sv` | `0x147604C28` | `server_t` |
| `cg`, `cgs`, `cg_entities` | `0x1418BAF00`, `0x1419CAE80`, `0x1419D3650` | `cg_s`, `cgs_t`, `centity_s[2048]` |
| `clientUIActives`, `clients` | `0x141B358B0`, `0x141B35AB0` | `clientUIActive_t`, `clientActive_t` |
| `clientConnections`, `cls` | `0x141E09190`, `0x141E6A7A0` | `clientConnection_t`, `clientStatic_t` |

Where a PC offset can be read instead of inferred:

- **Netfield tables hold raw struct offsets.** `playerStateFields` (`0x140809F40`, 262 entries), `entityStateFields`
  and its per-type variants, `clientStateFields`, `hudElemFields`, `archivedEntityFields`, `agentStateFields` and
  `objectiveFields` sit between `0x140808E50` and `0x14080E640`. An entry is 16 bytes on PC (8-byte offset, bits,
  change hints) and 12 on Xbox; the order matches, so the two tables align entry by entry.
- **Script field tables do too.** Entity fields are at `0x140801E00`, client fields at `0x1407FA310`, sentient fields
  at `0x1407F9F00` (48-byte entries), hud element fields at `0x1407FCA20` (56). The canonical string id in each entry is
  the same on both platforms.
- **Everything is a static on PC.** With one local client the Xbox pointers `cgArray`, `cgsArray`,
  `cg_entitiesArray`, `clients` and `clientConnections` became objects, so every field access is an absolute address
  and an array stride in code gives a struct size.

What differs from the Xbox layouts:

- **18 clients, not 12.** Every per-client array grows: `level.sortedClients`, `ScoreboardInfo.clientScores`,
  `snapshot_s.clients`, `cg.scores`, `bgs.clientinfo`, and `bgs.characterinfo` is 42 (clients plus 24 agents).
- **`scr_string_t` is 4 bytes**, except `sv.configstrings`, which stays 16-bit.
- **Ammo type and clip index are 64-bit**, so `GlobalAmmo` and `ClipAmmo` are 16 bytes.
- **More slots.** Seven action slots, nine weapon HUD icon overrides, eight `partBits` words, six vision set slots.
- **Names are 16 characters** in `clientState_s`, `client_t`, `clientInfo_t` and `clientSession_t.newnetname`;
  `clientState_s` has no `clanAbbrev`.
- **`physObjId` is 64-bit** in `gentity_s` and `cpose_t`; `netchan_t` has a `qport` after the address and `netadr_s`
  ends with an address handle index instead of `localNetID`.
- **No cache-line alignment.** `playerState_s` is 13096 bytes with 8-byte alignment; the snapshot structs follow it.
- **Arrays replace pointers at the end of `clientActive_t` and `serverStatic_t`.** `cl` continues with
  `clSnapshot_t` entries at offset 57608, and `svs` with snapshot data after the client array; the structs stop where
  the layout stops being known.
- **Bit-fields are allocated from the low bit in declaration order.** `Weapon` and `clientLinkInfo_t` keep their
  numeric encoding instead, so their declaration order is the reverse of the Xbox one.
- **Enumerators come from Xbox and only some were checked.** `connstate_t` is 10 when active (11 on Xbox),
  `serverState_t` is 1 in game (2), `NS_SERVER` is 1 (2); those three list only the values seen on PC.
- **`bgs_t` has one more callback.** PC inserts a slot after `AttachWeapon` that adds a model by name to a
  `DObjModel` list (`G_AddDObjModel`, `0x1403E4490`, on the server), so `SafeDObjFree`, `GetOrigin`, `GetAngles`,
  `GetDObj` and `AllocXAnim` each sit one slot later than on Xbox. `G_InitGame` fills them in order; calling
  `GetDObj` through the Xbox slot calls `GetAngles` with a garbage output pointer.

A member named `unknown_<offset>` exists on PC and has no Xbox counterpart to take a name from. `GfxFog`,
`visionSetVarsBase_t`, `SpawnTraceRecord`, `MigrationPers` and the script tables of `animScriptData_t` have a known
size and an unknown interior.

## Asset structs

`games/iw6/src/game/structs/assets.hpp` holds the fastfile asset types, converted from x64-zt's IW6 `structs.hpp` by
renaming alone. The size and last-member offset of every struct are pinned from x64-zt's MSVC layout.

- **`DB_GetXAssetTypeSize` (`0x140340E50`) is the engine's own size table.** It jumps through one `mov eax` handler per
  asset type (IDA sizes the switch at 28 cases; it has 63), and every asset struct matches its handler but the weapon's.
  That one returns 2712, the size of `WeaponDef`, while `Load_WeaponCompleteDef` streams 296 bytes and `Load_WeaponDef`
  2712.
- **`ui_map`, `aitype`, `mptype`, `character` and `xmodelalias` have no handler** in the MP build, and no struct.
- **x64-zt's name aliases are gone.** It wraps the first field of most assets in a union with a second member called
  `name`; here only `name` is left, and `Material` keeps `info`, which starts with it.
- **`WeapAnimFiles` has no range markers.** x64-zt ends it with `num_weap_anims`, `viewmodel_start` and the like,
  which repeat values; without them every value has one name for reflection and the config file.
