# Pathfinding: a NaviOctree and A*

The NaviOctree, its view, critters going by it the search and npcs following a way are in (2026-12-29, [navi](../modules/navi.md)). Npcs walk where they want to go (home, a target, a town) round terrain, instead of straight at it.

## Why

- Npcs steer straight at a target: wander, attack, follow, and the home leash (`wander_system`) all set
  `TargetPosition`, `npc_move_system` heads at it.
- A hill, a wall or a cave between them leaves an npc stuck.
- Npcs should remember where they were and walk home (doc/todo/next.md, Characters and Npcs).

## The plan

1. **A NaviOctree:** each chunk keeps how good it is to walk anywhere in it, made from its voxels.
2. **A\*** over it, from an npc to its goal, giving a few waypoints.
3. **Npcs follow** the waypoints with the existing steering. Wander, attack, follow and home just set a goal.

## The NaviOctree

One octree a chunk for every npc (`NaviOctree`), made from the world as it generates, beside its voxels as its `LightOctree` and
`GravityOctree` are. It's a heat map: a byte a node, how good it is to walk there. It takes the place of the two octrees this plan had, one for
where an npc can stand and one for what pulls and pushes (2026-12-29).

| Heat | Where |
|---|---|
| 0 | nobody can stand: solid, no floor, no room over it |
| cold | water, a ledge over a drop, beside a fire |
| mild | open ground |
| warm | nearer a town, by its distance |
| hot | roads, doorways |

- **Stand:** air with a solid voxel under it, and enough air above for a character (2 voxels)
- **Air over it:** up to 3 blocks up has its ground's heat, so flat ground closes and an npc in a hop still reads it
- **Coarse nodes:** children of one heat close into one node, as voxels do. A flat field is a few big nodes, not 4096 cells, so a long way over it
  is a few steps
- **A town's warmth** goes by the distance to it, so a chunk works out its own heat and never waits for its neighbours
- **Between chunks:** an edge cell's neighbour is in the next chunk. The nearby getter (`getv_nearby_*`, 27 chunks) already reads across
- **Built:** on a worker when a chunk's voxels generate or change, from the voxel octree. Its lock is held while reading
  (doc/engine/thread_safety.md)
- **Lods:** only full detail chunks near the player need it, the same ones npcs spawn in (`NpcSpawnZone`)
- **What moves isn't in it:** a monster or a player is sensed by the npc itself, so the heat only changes when the world does
- **Seen:** the ground painted by its heat, by a gizmo, made with it, and over it live where each npc heads and the way it has left to go. A tool films
  it

One heat for everyone can't say where one npc's own home is. That's what the search is for: A* over the same octree, a hot node costing less, so
the way home goes along the roads.

## Who uses it how

| Npc | Reads |
|---|---|
| Critters | the heat beside them: they wander to where it's as warm or warmer, and stray off to open ground now and then, never into a 0. No search, no brain, today's behaviours |
| Lower monsters | the same the other way: they keep to the mild and the cold, so a town isn't where they gather |
| Villagers | the same, and a search when they have somewhere to be |
| More complex npcs, later | the search's next point is a sense of their brain ([neurals](neurals.md#two-small-brains-for-an-npc)), and a memory of their own |

## Npc memory: smarter npcs know more

- A smarter npc keeps its own small memory octree (`MemoryNode`): places it's seen, where it found food or danger,
  its own focal points (its house, its workplace).
- It reads its memory over the shared heat: a guard knows the town's gates, a thief knows the back ways.
- Simple npcs (slimes, chickens) have none, they only read the shared heat.
- Memory fades (strength decays), so it stays small.

## A*

- **Nodes:** level squares of ground, as wide as the widest NaviOctree node over them: a node alone can hold air over ground of two heights.
  Neighbours: those touching its sides, across chunks too.
- **Cost:** distance, less over hot nodes and more over cold ones, and more for a step up.
- **Heuristic:** straight line distance to the goal.
- **Limits:** a search that has got to 4096 places is given up, there's no way and it walks straight, as now. 512, the first guess, is under what 90
  blocks take (923 over open ground, 2644 over hills).
- **Out:** the waypoints, where one place is left for the next, smoothed (one is skipped when going straight costs no more, so a corner of a road
  isn't cut over the grass).
- **Where it runs:** a path request component on the npc (`PathGoal`), a system answers them on workers, 32 places
  a search and 1 ms a worker each frame. Waypoints go in `PathWaypoints` (an array component).

## Following

- **Steering:** a `path_follow_system` sets `TargetPosition` to the next waypoint. At it, the next.
- **Behaviours set goals:**
  - **wander:** a random walkable point near home (in the leash)
  - **attack and follow:** the target's position, repathed when it moves far
  - **home:** home
- **Stuck:** no progress for a few seconds, repath. Failing twice, it falls back to walking straight (and jumps, `Jumper`).
- **Remembering:** a despawned npc keeps where it was (its last position, a component on its home's record). Back in range,
  it spawns there and walks home.

## Steps, each tested

1. (done) NaviOctrees for chunks, and the gizmo that shows them. `tst navi_octree`: a flat chunk is a few big nodes, a wall is 0, a road is hotter than the
   grass by it. Critters wander by the heat from here on.
2. (done) A* on one chunk, then across chunks. `tst path_search` (pure, made up octrees):
   - round a wall
   - up a step
   - no path out of a sealed room
   - along a road that's longer
   - a few places over open ground, some of them a frame, and none past the limit
3. (done) Npcs follow paths, through doors. `tst npc_path_door`.
4. Behaviours use goals: home at dusk is in (`tst npc_homes`), wander, attack and follow aren't.
5. Remembering where they were. `tst npc_return`: despawned away from home, it comes back there and walks home.

## One view of what an npc is up to

Agreed 2026-12-29, made 2026-12-30: over an npc what it does and why, where to, who it goes round, what it senses, its home, its brain.

- It grows from the npc view ([src/ai/dbg](../../src/ai/dbg/_.c), "Npc Gizmos"): it has npcs' ways and the ground's heat in the world already, a switch that
  costs nothing off, and a tool that films it (view_navi). The debug label is one text on the screen about anything, the inspector lists
  components, not what they come to, view_ways and view_motion are staged scenes
- A part is one line, a function of the module whose data it says (`npc_says_add`). The words over an npc, in the terminal and in a film's text are the
  same ones
- Who: whoever an open inspector is on, picked by a click in the scene window, else the last one a player looked at, or the one a film goes along with.
  Kept on who looks, not on the npc
- **Why** isn't held by an npc: a behaviour is a byte, a way asked for doesn't say what for. It's worked out again by the very functions that decide
  (is it night to it, is it badly hurt, does it stray), so it can't drift from them. What those can't tell isn't said

## Cost

- Memory: a byte a node, sparse, only for chunks near the player.
- Cpu: building on voxel changes (on workers), and searches with a node limit and a per frame budget.
- Main thread: none. Requests and answers are components, read and written on workers.

## Open questions

- Characters of different heights (slimes 1 voxel, bigger beasts 3): one NaviOctree for the tallest, or one per height?
- Flying and swimming npcs: their own walkable rules, later.
- Should towns keep their own coarse road graph for long trips between them, over A*?
- Memory size limits per npc, and saving it with the npc.
