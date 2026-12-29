# Navi

How good every place is to walk to, for npcs: a heat map a chunk that all of them share ([plan](../plans/pathfinding.md)).
A submodule of ai ([src/ai/navi](../../src/ai/navi/_.c)), whose behaviours go by it. Ai is imported after terrain, blocks and regions, whose
data it's worked out from. Towns and npcs come after it: a town only tags its zone, and npcs say which chunks have one.

## The heat
`NaviOctree` beside a chunk's voxels, 0 to 255 a node, closed where all under it are alike (doc/modules/octrees.md).

| Heat | Where |
|---|---|
| 0 `navi_none` | nobody can stand: solid, no ground 3 blocks under it or no room for a head |
| 32 `navi_cold` | liquid under it, a ledge over a drop of 4, beside a fire |
| 64 `navi_mild` | open ground |
| 65 to 160 `navi_warm` | in a zone people live in and round it, a step colder each 16 blocks, gone after 64 |
| 224 `navi_hot` | on a road, in a doorway |
| 255 `navi_unknown` | nothing's worked out: whoever reads it does as if there were no heat |

- What makes a block hot or cold is its own: `BlockRoad`, `BlockDoor`, `BlockFire`, `BlockWaterLevel`. A zone is one people live in by
  `ZoneSettled`, which a town's prefab has
- The air up to 3 blocks over a place has its heat too, so an npc in a hop still reads its ground, and flat ground is a few big nodes

## When it's worked out
- A chunk has one while npcs spawn in it: `npc_zone_heat_system` (npcs) puts it on as the chunk's `NpcSpawnZone` turns on and takes it off after
- `navi_build_system` works it out on a worker, a frame after its voxels or those round it generate, load or change. An edit makes again
  only the chunks that read that block (`navi_voxels_event`)
- It's built aside and set whole at the merge, so reading one takes no lock

## The way to somewhere
An npc asks with `navi_path_to(world, e, goal)` and has its way as `PathWaypoints` once it's found, empty if there is none. It's an A* over the
heat itself ([fun/path.c](../../src/ai/navi/fun/path.c)), on the workers and with no lock.

| Component on the npc | What |
|---|---|
| `PathGoal` | where to, dirty each time it's asked |
| `PathPlaces` | the search under way: each place it's got to, what the way there costs and from which. Gone once it's over |
| `PathWaypoints` | the way, points on the ground, each straight from the last and 16 blocks off at most. The last one stays till the next is found |

- A place is a level square of ground, as wide as the widest node of the heat over it: open ground is squares of 4, a slope single blocks
- It steps up a block where there's room to hop, down 2, and never where nobody can stand, into water deeper than it can stand in or over ground with no
  heat worked out
- What a block costs goes by its heat: a road 1, open ground 1.9, a ledge or water 2.6, a step up one more. So a way goes along a road till that's
  nearly twice as long
- Spread over frames: `path_search_system` goes on from 32 places a frame for each search, for 1 ms a worker (`zox_sys_budget`), and one that's got to
  4096 places is given up (`navi_path_most`). Asked again meanwhile, it begins anew
- The points are what's left after each shortcut one can walk straight for no more than the way it skips, as wide as who walks it

## Gone along
An npc with a way walks it (ai's `path_follow_system`): its `TargetPosition` is the first of its `PathWaypoints`, dropped once it's there, so what's left is
the way still to go. After the last the component goes too. Doors on it: [npcs.md](npcs.md#how-they-move).

## Seen
The gizmos window's "Npc Gizmos" paints the ground by it and draws where each npc heads, its whole way if it has one, `bash bsh/tool.sh view_navi` films both
([tools](../engine/tools.md#view_navi-what-npcs-ai-is-up-to)). What's made from a chunk's heat goes by `NaviBuilt`, dirty each time it's worked out anew.

## Functions others use
| Function | What |
|---|---|
| `navi_heat_at` | the heat at a block of a terrain |
| `navi_path_to` | asks for the way to somewhere |
| `NaviReader`, `navi_read` | the heat of many blocks one after another: a chunk is found once while they're in it. On the stack, for one function |
| `navi_way` | a way from a place to a taste (`NaviTaste`: the least and most heat on it, the least where it ends): the one wanted while there's room, else the longest to either side, zero if there's none |

## Tests
- `navi_octree` — flat ground, a wall, a road, a pit, water, a fire, a town's warmth, an edit and stairs up into the chunk over it, in bare chunks
- `path_search` — ways over made up octrees: a wall, a hill, a road, a sealed room, open ground, and asked for by an npc
- `npc_path_door` (ai) — a way gone along, through a door
- `npc_wander_heat` (ai) — critters and monsters wander by it
- `npc_zone_heat` (npcs) — a chunk has its heat while npcs spawn in it
- `perf_navi_octree` — what a chunk's costs, its time and bytes, in realms of 5, 210 and 255 blocks. On 2026-12-29, an optimised build of a 16 block chunk: hilly 118 us and
  28 KB, flat 83 us and 10 KB
- `perf_path_search` — what a search costs. On 2026-12-29, an optimised build, 90 blocks off: open ground 923 places in 28 frames of 0.11 ms, hills
  2644 in 80 frames of 0.22 ms, its points 0.2 ms once. One given up at 4096 places, 124 frames of 0.37 ms
