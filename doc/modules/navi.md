# Navi

How good every place is to walk to, for npcs: a heat map a chunk that all of them share ([plan](../plans/pathfinding.md)).
A submodule of ai ([src/ai/navi](../../src/ai/navi/_.c)), whose behaviours go by it. Ai is imported after terrain, blocks and regions, whose
data it's worked out from. Towns and npcs come after it: a town only tags its zone, and npcs say which chunks have one.

## The heat
`NaviOctree` beside a chunk's voxels, a byte a node, closed where all under it are alike (doc/modules/octrees.md).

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

## Seen
The gizmos window's "Npc Gizmos" paints the ground by it and draws where each npc heads, `bash bsh/tool.sh view_navi` films both
([tools](../engine/tools.md#view_navi-what-npcs-ai-is-up-to)). What's made from a chunk's heat goes by `NaviBuilt`, dirty each time it's worked out anew.

## Functions others use
| Function | What |
|---|---|
| `navi_heat_at` | the heat at a block of a terrain |
| `navi_way` | a way from a place to a taste (`NaviTaste`: the least and most heat on it, the least where it ends): the one wanted while there's room, else the longest to either side, zero if there's none |

## Tests
- `navi_octree` — flat ground, a wall, a road, a pit, water, a fire, a town's warmth and an edit, in two bare chunks
- `npc_wander_heat` (ai) — critters and monsters wander by it
- `npc_zone_heat` (npcs) — a chunk has its heat while npcs spawn in it
- `perf_navi_octree` — what a chunk's costs, its time and bytes. On 2026-12-29, an optimised build of a 16 block chunk: hilly 118 us and
  28 KB, flat 83 us and 10 KB
