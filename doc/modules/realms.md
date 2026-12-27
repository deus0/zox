# Realms

What a realm is and how it generates: the realm entity carries the `Realm` tag, a seed and its own clock, so what is
in it follows it, paused it stops (timing). Generating itself is core's (`Generating`, src/_/fun/generate.c); this
module only says when a realm generates, holds a start taken while one already generates, and links to realms.

| Where | What |
|---|---|
| `src/realms/com/` | `Realm` (the realm entity), `RealmLink` (an nf link to a realm), `RealmGeneratePending` (a start held while it generates), `WorldHeight` |
| `src/realms/set/` | `world_height_default`, a new realm's height, its least and the menu slider's most |
| `src/realms/pre/` | the `realm` prefab (`spawn_prefab_realm`: `Realm`, `Seed` 666, `GenerateCounter` 0, empty `FolderPath`, its own clock) and `get_linked_realm` |
| `src/realms/fun/` | `realm_generating`, `realm_generate_start`, `world_height`, `terrain_world_scale` |
| `src/realms/sys/` | `realm_generate_pending_system` |

## Components

| Name | What it holds |
|---|---|
| `Realm` | tag, no data: marks the realm entity (the prefab sets `Seed` 666, `GenerateCounter` 0, `FolderPath` empty, `ClockTime` 0, `ClockDelta` 0, `ClockScale` 1) |
| `RealmLink` | nf link, no data: names the realm entity another entity belongs to |
| `RealmGeneratePending` | tag, no data: a start asked for while the realm generates, held till it is done |
| `WorldHeight` | byte: the realm's chunks above and below its middle. Given as it spawns (`world_height_default`), changed only before its terrain is made |
| `WorldBlockTrees` | tag, no data: its trees are of whole blocks, not grown of fine voxels ([its trees](#world-trees)) |

## Systems and events

| Name | Where | What it does |
|---|---|---|
| `realm_generate_pending_system` | sys/_.c | on an entity with `Realm` and `RealmGeneratePending` that is not `Generating`, removes `RealmGeneratePending` and adds `Generating`, starting the held start |

One query, `[none] realms.Realm` and `[none] realms.RealmGeneratePending`, on `zoxp_update`. No observers here.

## Functions others use

- `realm_generating(world, realm)` (fun/_.c): whether a realm generates or is held to start again. Used by
  src/chunks/chunks3/io/sys/block_table.c, src/sky/sky3/sys/spawn.c, src/stats/sys/character.c,
  src/games/sys/state.c, src/debug/dbg/realm_blocks.c, src/debug/tol/block_views.c, src/towns/dbg/maps_dump.c
  and by tests (gam/zoxel/tst, gam/zeland/tst, gam/zixel/tst, src/parts/tst, src/models/tst, src/terrains/voxel/tst)
- `realm_generate_start(world, realm)` (fun/_.c): starts generating, or holds it pending when one already
  generates. Used by src/debug/fun/realm.c, src/editor/eve/menubar.c, src/games/sys/state.c,
  src/debug/dbg/realm_blocks.c, src/debug/tol/block_views.c, src/towns/dbg/maps_dump.c and by tests
- `world_height(world, terrain)` (fun/_.c): a terrain's height, its realm's `WorldHeight` (`realm_world_height` from the realm). A
  terrain with no realm, as in tests, has a new realm's
- `terrain_world_scale(height)`: how much the land grows with it, 1 at 4. A terrain's climate keeps it as it begins (biomes)
- `get_linked_realm(world, e)` (pre/_.c): the entity a `RealmLink` names. Used only by src/debug/fun/filepaths.c

## World height

Each realm has its own, so two realms can differ, and a world played never changes under its player.

- picked in the new realm menu's World tab (src/huds/ins/realm_new.c), its slider sets the realm the menu is for
- saved in its [realm.txt](saves.md#realmtxt), sent with its seed to who joins its room (src/games/net)
- its land's heights, hills, biomes, lakes and sea all grow with it ([world generation](../features/world_generation.md))
- a new realm starts at 3, 2 on a headset, or `--vertical`'s. Heights are bytes, so past 16 there's only more sky
- tst world_height (heights), realm_height (the menu, saved)

## World trees

A realm's trees are grown of fine voxels ([trees.md](../design/trees.md)), or of whole blocks as they were before (`WorldBlockTrees`).
Picked with the switch under World Height, saved and sent the same way. Only a game with both kinds offers it
(`world_trees_choice`). With the tag, zoxel's realm makes no `BlockTree` blocks, so its biomes plant trees of wood and leaves.
Tst: realm_height (the menu, saved), realm_biomes (the blocks), network_host_game (sent).

## Tests

None of its own: the games' realm tests generate whole realms through it (gam/zoxel/tst).
