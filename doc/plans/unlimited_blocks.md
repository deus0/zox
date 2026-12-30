# Unlimited blocks in a realm (2026-12-29, steps 1 to 4 built, changed 2026-12-30)

**A voxel in a chunk's tree goes back to one byte, a place in its chunk's map of the realm's blocks it holds** (decided 2026-12-30, A below). Two bytes were free only
as a node has empty bytes: a smaller node, with the smallest voxels by eight ([octrees.md](../modules/octrees.md)), has none, and eight of one byte fit where its
pointer is. What this page says of B is to be written again for it, before step 6. Of what's built only the node's value (step 2) turns back:

- a realm's block is a number of two bytes wherever it's outside a tree, as steps 3, 4, 5 and 7 have it: edits, rays, generators, grids with a border from 26 other chunks,
  a border kept after its chunk went
- so a tree is read through its chunk's map as a grid is filled or a voxel asked for, and written through it, one place each for that
- to say: how a map grows as workers write, when an entry goes, and what a chunk of more than 255 kinds does
- simple first: a plain map, one function to read a voxel through it and one to write, no second way beside them

A realm holds 255 blocks: a voxel is a byte, its block's place in the realm's `BlockLinks` plus one, 0 air. The game's has about 200 (counted from what it
spawns). Nothing stops the 256th: its `BlockIndex` wraps to 0, it's placed as air, and the 257th is the first block again.

The idea to look at was a map on each chunk of the realm's blocks it holds, a voxel's byte a place in that map. What it's for is a realm without the limit,
chunks no bigger, and saves that stay right when the realm's blocks change.

## Recommended

**A voxel holds its realm's block in two bytes, and the map goes with a chunk's bytes in its file and what's sent, not in its memory.**

- `VoxelNode` is 16 bytes: a pointer (8), its value (1 before step 2), its type (1) and 6 bytes of nothing, there to keep the next pointer aligned. A two byte value uses
  one of those. So a chunk is no bigger, which is what the map was to pay for
- A voxel is the same number in every chunk of a realm, as now. Nothing that looks across a border has to translate
- In a file the numbers do have to be explained, as they move when blocks are added. There the chunk writes its map: the lasting ID of each block it holds
- A realm can hold 65535. Long before, the blocks' pictures run out of room (below, The gpu)

## The choice

| | A. a map on each chunk | B. two bytes, map in files (recommended) | C. two bytes, `blocks.txt` as now |
|---|---|---|---|
| a chunk's octree | the same | the same | the same |
| more a chunk | its map, about 60 to 80 bytes for 5 to 20 kinds | none | none |
| a voxel read alone | then its chunk's map, under the same lock | as now | as now |
| two chunks side by side | two maps, joined for each mesh, light step, ray and search | as now | as now |
| who writes blocks | every one adds to the map first | as now | as now |
| a chunk with over 255 kinds | needs a second way of holding voxels | nothing special | nothing special |
| what a missed place does | reads another block, only where two maps differ | cuts a number over 255, the same each time | as B |
| a realm's blocks change | its files stay right | its files stay right | every saved chunk is rewritten |

What decides against A isn't time. A map is looked up once a node, and joining 27 small ones is a few microseconds a mesh (worked out). It's these:

- **A mesh needs one numbering anyway.** Its grid holds its chunk and a border from up to 26 others. No chunk of them need pass 255 for all of them
  together to, so the grid would be two bytes too, or have a limit nobody could explain
- **A border is kept after its chunk has gone.** `GridBorderSamples` holds the voxels of an unloaded neighbour, whose map went with it
- **A chunk of 4096 voxels can hold more than 255 kinds**, a museum or a player's store. The map then needs a wide form of the same tree, which is B with a
  map on top
- **Every reader has to be found for A to be right.** A byte that's a place and a byte that's a block look the same to C. In B only what keeps a voxel in a
  byte is wrong, and a test realm whose first 300 blocks are fillers shows each of those

A does have one thing B doesn't: it says at once which blocks a chunk holds. [Lit blocks](lit_blocks.md) wants to know if any of a chunk's changes by
light. That's one tag or count on the chunk, added with what needs it.

Four bytes a voxel would fit the node as well. Grids and what goes to the gpu would be four times as big for nothing, and a smaller node later
([octrees.md](../modules/octrees.md), 8 byte nodes) has room for two only.

## In memory

- **The tree** (built 2026-12-30). All octree types share one set of functions, which read the value as a byte. The value is made two bytes in every type, not only in voxels:
  they all have the same empty bytes, so none grows and no function is told which it has. Light, bones and heat go on under 256. The quadtrees of 2D worlds
  the same
- **Grids** are for one function's work and stay bytes for light, bones and models. A terrain's voxels get one of two bytes
- **Coarse lods** need nothing: an open node's value is its children's commonest, or what generation wrote, and either is the realm's number
- **Models** are `VoxelNode`s of palette colours, 255 at most. They stay as they are, and their grids stay bytes
- **An edit** (`VoxelNodeUpdate`: `value`, `old_value`), a ray's voxel (`RaycastVoxelData`), a place to build (`BlockPlace`) and `BlockIndex` become two
  bytes

**A block's number mustn't move while its realm is loaded.** `realm_blocks_dirty_system` numbers them all again from the realm's children. One made during
play, under a biome, could move others, and loaded chunks would show the wrong blocks. A block that has a number keeps it, a new one gets the next.

## Who reads and writes a voxel as a realm's block

Found by grep, tests and tools left out. In A each would need its chunk's map. In B the last column is all that changes. "Workers" are many threads at
once, "main" the main thread.

| Module | What | Runs on | Changes |
|---|---|---|---|
| **Writes** | | | |
| heights | `landfill_chunk_system`: ground, ores, sea | workers | numbers it holds: two bytes |
| caves | `cave_carve`: air only | workers | none |
| dungeons | `dungeon_chunk_system`, chests. `dungeon_block_system` by the queue | workers, main | `DungeonBlocks` |
| towns | `town_walls_system`: homes, shops, walls (`HomeBlocks`, `Building`), what may be smashed (`smash[255]`) | workers | those structs, the list its real length |
| vegetation | `vegetation_chunk3_system`: grass, trees of blocks | workers | numbers it holds |
| biomes | `biome_block_index`, `biome_pick_blocks` (`uses[256]`) | workers | what it returns, the list its real length |
| chunks3 | `voxel_update_queue_system`: every edit, under the chunk's lock | workers | the edit's fields |
| terrains | `water_flow_system`, by the queue | main | `WaterLevels` |
| items, vodes, skills | placing, breaking, multi blocks, by the queue | main | the values passed |
| chunks3/io, chunks3/net | a file read, edits heard | workers, main | below |
| the game | its menu's halls (`menu_block_at`), few blocks of its own | main | the type only |
| **Reads** | | | |
| meshing3 | cpu grid (`build_grid.c`), borders at other lods (`border.c`), which materials a chunk has (`materials.c`) | workers, main as meshes spawn | grid of two bytes, tables |
| lights3 | flood, dark, beams, edits, emitters, smooth light, gpu grids | workers | tables, grid |
| lights3 gpu | dispatch and draw (`gpu_mesh.c`) | main | below |
| colliders3, terrains | a body's ground (`voxel_ground`), inside a block, unstuck, gravity, underwater, swimming | workers | tables |
| ai/navi | the heat map, 27 chunks (`navi_ground_read`) | workers | table |
| vrays | `chunk3_raycast_system` | workers | the voxel it gives |
| vodes3 | spawning block models (its `blocks_length` is a byte), lods, damage, their light | main and workers | numbers, table |
| pickups, characters, portals | drops (`old_value`), footsteps, ground under a portal | main | numbers |
| tunks | the map's colours, down a stack of chunks | as a map is drawn | none, its table is the realm's length |
| blocks2, chunks2, meshing2, colliders2, tiles | the same for 2D worlds: `TileNode`, `PlaceBlocks[256]`, `uvs[look * 256 + index]` | both | tables, the tree |

56 lines name a voxel's byte on the line it's read (grep). More hold one by a parameter or a struct.

A map read while an edit adds to it isn't a question in B: the realm's `BlockLinks` is only read once a realm is made, as now, and a chunk's tree has its
lock.

## The tables

Most readers ask what a block is, solid or see through, by a table of 256 bytes filled from every block of the realm. Some fill it once a run, some for
each chunk: the materials a chunk has, the sides of a voxel, the heat map, block models' light. At 1000 blocks that's five times today's work each time.

So a table is as long as the realm's blocks, and a block is asked about when it's first met. It lives on its function's stack, as now, and nothing is kept.
The cost then goes with the kinds a chunk has, not with the realm's, and should be under today's from the start. This is worth having by itself, and is the
first step.

**Built 2026-12-30**: `link_table` ([link_table.c](../../src/collections/link_table.c)), and `block_table` over a realm's blocks
([solids.c](../../src/blocks/fun/solids.c)), one function a question (`block_material_of`). Read by meshing, lights, block models, collisions, portals,
rays, water, swimming and the heat map. Still 256 long, as each is a voxel's byte: what the shaders take whole
(step 5), 2D's (step 7).

`perf_realm_blocks`, an optimised build, microseconds a chunk, 6 runs each way in turns, before then after:

| | 210 blocks | 255 blocks |
|---|---|---|
| its materials | 2.8, 1.0 | 3.2, 1.0 |
| its mesh | 67, 63 | 66, 61 |
| its smooth lights | 88, 90 | 87, 88 |
| a flood step | 1.1, 0.7 | 0.8, 0.5 |
| a block model's light | 2.4, 0.6 | 2.8, 0.6 |

The heat map and bodies are the same within what two runs differ by. A chunk's costs no longer go up with the realm.

## A node of two bytes

**Built 2026-12-30**: `value` is a `ushort` in every type, a node still 16 bytes. The functions of both trees take and give it. What still cuts a number over 255,
each its own step: the gpu's grids and flat node (5), files (6, a chunk's is
written as before), 2D's flat arrays and `collider_grid2`'s table of solids (7).

Before and after in turns, an optimised build, 8 runs each way, the middle one:

| | before | after |
|---|---|---|
| a chunk's mesh, 210 blocks | 84.5 us | 83.3 us |
| its smooth lights | 119.8 us | 120.5 us |
| its materials | 1.64 us | 1.64 us |
| a flood step | 1.22 us | 1.07 us |
| a world meshed (`perf_meshing`) | 72.2 ms | 73.7 ms |

The same within what two runs differ by, bodies (`perf_voxel_bodies`) too.

## What carries a voxel

**Built 2026-12-30**: whoever reads a voxel and keeps it has a `ushort`: an edit (`VoxelNodeUpdate`, its `value` and `old_value`, still 16 bytes), a ray's hit
(`RaycastVoxelData.voxel`), a place to build (`BlockPlace`), a building's boxes and pieces, what landfill, trees, towns and dungeons put down, water's
levels, the block a body is in (`InsideBlock`), and the readers in light, collision and the maps. Lists of 256 blocks there are as long as they need to be.

- Edits shared with a room and kept in a file name their block by its ID already, so no packet carries a voxel and there was nothing to do in one
- `lint_style`'s rule `voxels` fails on a new one: `getv_VoxelNode`, `getv_TileNode` or a `BlockIndex` kept in a `byte`, or returned as one. A model's
  voxels are colours of its palette and stay bytes, so src/models, src/parts and src/bones aren't looked at. It can't see a node's `value` read by its
  field, or one passed on
- What's left of it is in bsh/lint/style.txt, each with its step: `block_table.c` (6), `chunk2_read_tile`, `place_blocks_add` and 2D's scenery (7)

Before and after in turns, an optimised build, 8 runs each way, the PC busy with other work. The least, then the middle one:

| | before | after |
|---|---|---|
| a chunk's mesh, 210 blocks | 62.0, 78.3 us | 63.6, 80.9 us |
| its smooth lights | 87.9, 113.7 us | 90.1, 118.8 us |
| its materials | 1.01, 1.48 us | 1.05, 1.56 us |
| 768 block models placed (`perf_vode_edits`) | 4.0, 4.5 ms | 3.8, 5.7 ms |
| spawned | 29.3, 32.0 ms | 28.2, 39.1 ms |
| removed | 42.9, 49.4 ms | 42.4, 57.7 ms |

The least are within 4 in a hundred. The middle ones are higher after, from three runs the PC was slow in as a whole.

## The cpu's grid

**Built 2026-12-30**: the grids a chunk's faces and smooth light are made from hold a `ushort` a voxel (`voxel_grid`, `smooth_grid`). Light in them, and
a model's whole grid, stay a byte: the functions that fill one from a tree are told how big a cell is.

- What a mesh draws and what hides its faces is asked of a block as it's met, and kept after the voxels in the same buffer, as long as the realm's blocks
- A number past 255 is still cut where a grid goes to the gpu (`voxel_grid_pack`) and where a mesh keeps its border (`GridBorderSamples`), both step 5
- `bash bsh/tool.sh voxel_bytes` lists each place left that cuts one, by the compiler's word: 13. Step 5 has 2, step 6 has 2, step 7 the rest
- `--export` writes a voxel in two bytes and as many materials as there are blocks

Before and after in turns, an optimised build, 22 runs each way (8 for the grids alone), the PC busy with other work. The least, then the middle one:

| | before | after |
|---|---|---|
| a world meshed (`perf_meshing`) | 62.3, 73.6 ms | 60.4, 74.1 ms |
| a chunk's mesh, 210 blocks | 61.8, 84.5 us | 64.4, 86.9 us |
| its smooth lights | 87.6, 120.5 us | 90.3, 125.8 us |
| a grid with its light, 16 a side (`perf_lights`) | 2.20, 3.22 ms | 1.85, 3.42 ms |

The least are within 5 in a hundred. The first way was 7 slower for a world: each face cut its neighbour's number to the tables' length. So a number past the
realm's blocks is made the first past them in one pass as the grid is filled, and a face looks no more. Air is passed over first, and a tree's smallest cubes are
written without the loops for a big one.

## The gpu

| | Now | Then |
|---|---|---|
| a mesh's grid, terrain's depth 4 (18 a side) | 5832 bytes | 11664 |
| at depth 5 (34 a side) | 39304 | 78608 |
| all it uploads at depth 4, one light grid | 11664 | 17496 |
| 60 meshes in a frame, a streaming burst | 0.7 MB | 1.0 MB |
| `GridBorderSamples` a mesh at depth 4 | 6944 | 6944: two samples of two bytes, one byte unused, become one of four |
| `TilemapUVs` | 192 bytes a block | the same, and 8 for what the block is |

- **What a block is** goes to the shader as uniforms for 256 blocks: drawn, hides, stops light, seals, height. For terrain it becomes one number a block
  beside its uvs, in the buffer that's there already, so no new binding. The shader works out drawn and hides from the block's material and the mesh's.
  Models keep their uniforms and their grid of bytes
- **A vertex** packs the voxel into 8 bits of a float that has no room for 16. The draw uses it only to look up the block's glow. So the vertex carries the
  glow itself, 8 bits in the same place, and the draw's table of 256 glows goes. The cpu's meshes do this already
- **The tilemap** holds pictures, not blocks, one to six a block, in a square that doubles. At 16 pixels each a 2048 texture, the least a phone must take,
  holds 16384. At 64 pixels it's 1024, and 4096 on a texture twice as wide. So big pictures are the next limit: with six sides each at 64, 170 blocks fit
  the one and 680 the other. Splitting it is a plan of its own when a realm needs it, but a map that won't fit is to be logged

## Files

A chunk's file starts with its map, then the octree as now:

```text
map       how many (2 bytes), then each block's ID (its length, 1 byte, and its text)
octree    each node: its place in the map plus one, 0 air (1 byte, 2 if the map is over 255), has children (1 byte)
sections  as now
```

- The map is made as the chunk is written, from what's in it. So nothing is added to or taken off a map during play, and a block with nothing left of it
  isn't written
- `block_id_of`'s ID (`block_dirt_2`) is found in the realm once a kind as the file is read. About 10 kinds of about 15 letters are 160 bytes a file
  (worked out). Only edited chunks have files
- `blocks.txt`, `block_table_system` and its rewriting of every saved chunk go. A block added in front of others then costs nothing, and a file copied to
  another realm reads right
- A block the realm no longer has is air, as today
- Edited chunks from before are not read: they are made again from the seed

**Edits kept by themselves** (`ChunkEdits`, [net_sync.md](net_sync.md) step 7) are written the same way: their file has its map, then a place in it for
each edit.

**Sent**, a chunk's map would go again with each edit. A connection numbers names already (`trees_numbers`, [net_sync.md](net_sync.md)): a block's ID goes
once, a number of a byte or two after. An ID the other build doesn't have is seen as it comes, and the edit dropped, which nothing checks today.

Edits go this way already, in their file and to a room (`chunks3/edits/fun/bytes.c`): a block's ID once, a kind's number for each edit, up to 255 kinds at a time. No
packet carries a voxel.

## Memory and time

| | Now | Then |
|---|---|---|
| a chunk of 16 a side, nothing alike in it (4681 nodes) | 74.9 KB | 74.9 KB |
| the same with a map in memory (A) | | 74.9 KB and about 70 bytes |
| a worker's cpu grid, depth 4 | 5.8 KB | 11.7 KB |
| a chunk's file | 2 bytes a node | 2 bytes a node and about 160 |

All worked out from sizes, none measured. The one time that could rise is filling and reading a grid twice as big. `perf_meshing` before and after says so,
in the steps that change it.

## Steps

Each lands alone. Until step 7 no number passes 255, so the game plays the same after each.

1. **Tables by the realm's length** (built 2026-12-30, [above](#the-tables)), asked as a block is met: blocks, meshing, lights, collisions, water, the heat
   map. A block past what a voxel holds is logged and left out, no longer wrapped. Test: a bare realm of 300 blocks, the 300th's
   material, glow and collider asked for
2. **Two bytes in a node** (built 2026-12-30, [numbers](#a-node-of-two-bytes)), octrees and quadtrees. Test: the `octree_*` ones with values of 1 and 257, alike in their low byte: set, reduce, commonest
   child, copy, and a node still 16 bytes. The files' code writes a node's first byte by its address (`save.c`, `load.c`, `active.c`): a number goes
   between
3. **What carries a voxel** (built 2026-12-30, [below the node](#what-carries-a-voxel)): edits, rays, places to build, what generators hold. `lint_style` finds a voxel or a `BlockIndex` put in a byte.
   Test: an edit of 300 through the queue, then 44 over it, its `old_value` 300
4. **The cpu's grid** (built 2026-12-30, [below](#the-cpus-grid)). Test: a chunk of 1 beside a chunk of 257, one solid and one water, their faces and uvs. `perf_meshing` before and after
5. **The gpu's grid**, its blocks' numbers and the glow in the vertex. Test: the same two on both meshers. `gpu_mesh_uvs`, `gpu_mesh_materials`, and by eye
   on the headset
6. **Files with their map**. `block_table.c` goes. Test: a chunk saved, the realm's blocks shuffled and one taken out, the chunk read. One of 300 kinds
7. **`BlockIndex` two bytes**, a number kept once given, 2D with it. Test: the lit chunks' fixture with 300 fillers before its blocks, and the tests of
   edits, light, collision and rays run on it, so whatever still cuts a number fails. `SpawnBlock.index` with it. The game's own notes of a limit of 255 go
8. **`ChunkEdits` and IDs in what's sent**, as net_sync's step 7. They're in already: what's left is a test of it with a realm past 255

## Core

Nothing in src/_ changes: two byte components are there (`zoxc_ushort`). Two changes do reach far and want a yes first: the node's shape, shared by every
tree ([src/collections](../../src/collections)), and `BlockIndex`'s type, which each game compiles against.

## Decided (2026-12-30)

- A byte a voxel in a chunk's tree, a place in the map on its chunk, the same map in its file. Two bytes for a realm's block everywhere else
- A block a realm no longer has is air for good once its chunk is saved again, as today
