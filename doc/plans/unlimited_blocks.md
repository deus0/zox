# Unlimited blocks in a realm (2026-12-29, changed 2026-12-30, steps 1 to 6 built, 10 begun)

A realm holds 255 blocks until step 8. A voxel was a byte, its block's place in the realm's `BlockLinks` plus one, 0 air. The game has about 200.

**Now: a voxel in a chunk's tree is one byte, a place in a list on its chunk of the realm's blocks it holds. Everywhere outside a tree a block is the
realm's own number, two bytes**: grids for the cpu, the graphics card's with a list of their own (step 5), borders kept after a chunk went, edits, rays, generators. That
half is built (steps 3 to 5) and stays, the list too (step 6).

The list alone saves no memory: a node was 16 bytes with a byte or with two, and the list adds about 28 bytes a chunk (step 6). It's what makes the small nodes
after it possible (below), and a chunk's file simpler.

## The list

```c
zoxc_arrayd(ChunkBlocks, entity);   // on a chunk: the block of each kind it holds, by place. The first is air

typedef struct {
    VoxelNode* tree;
    ChunkBlocks* blocks;
} chunk_voxels;                     // what's passed round, so nobody has a tree without its list

ushort chunk_voxel(chunk_voxels voxels, byte depth, byte3 position);
byte set_chunk_voxel(chunk_voxels voxels, byte depth, byte3 position, ushort block, byte clean);   // 0: no place left for its kind
```

- **Numbers, not entities or plain bytes**, until step 8 puts the blocks there. Readers want the number: tables, grids and uvs go by it. An entity is 8 bytes and one more lookup each. A list of
  bytes (`zoxc_bytes`) is saved as any value is, but these numbers mean nothing in a file, where the IDs go. A number doesn't move while its realm is loaded (step 8)
- **It grows** in `set_chunk_voxel` alone: the block is looked for from the first, added at the end if it isn't there. Generators and edits all write
  by it, on worker threads. A file brings its list with its tree
- **Its lock is the tree's**, `VoxelNodeLock`. A writer holds it alone already, a reader shares it already. No second lock (`chunk_blocks_workers`: 16 writers
  on every thread, with the lock out it crashes)
- **An entry stays** while its chunk is loaded, used or not. Only a full list is gone through: those no voxel has go, and the tree's places are written again

## Who goes through it

`getv_VoxelNode` and `set_VoxelNode` stay for models. For chunks lint fails on them outside [chunk_voxels.c](../../src/chunks/chunks3/fun/chunk_voxels.c) (its rule
`voxels`; tests and the tools in `dbg/` it leaves alone). All of these go through it since the first half of step 6.

| | Who | How often it asks |
|---|---|---|
| **Write** | landfill, caves, dungeons, towns, vegetation | each voxel they put down |
| | `voxel_update_queue_system`: every edit, water and doors too | each edit |
| **Read a voxel** | light's flood, dark and beams | **each step, the hottest** |
| | a body's ground, inside a block, unstuck, gravity, rays | a few a body or ray. A body's ground keeps its chunks' trees and lists while it moves (`collider_tree3`) |
| | drops, damage, footsteps, portals, the map's colours | one at a time |
| **Walk the tree** | grids (`octree_fill_grid`), borders, a chunk's materials, the heat map, block models' spawning | each node |

- Whoever walks nodes asks `chunk_block_of(voxels, node)`, the same line `chunk_voxel` ends in: the list's block at that place, air past its end
- **A grid's fill** (`chunk_voxels_fill`) is given the list and the grid's own and writes places in that one, asked once a node, not once a cell, and searches nothing. Light and models have no list
  and fill grids of bytes (`octree_fill_grid`)
- Raw 0 is air and only air, so a check for air needs no list

To measure later, not planned: a generator asking for its block's place once and not at each voxel, light's tables going by place.

## The 256th kind in one chunk

A chunk is 4096 voxels, so a museum or a player's store could get there. A generator comes
nowhere near: over three loaded worlds, flown over, a chunk holds 1 or 2 kinds as a rule and 30 at the most.

| | |
|---|---|
| **The block isn't placed** (decided 2026-12-30) | unused kinds are cleared first. Then the player keeps the item and is told why. The skill asks before it takes the item, the queue refuses what still comes. Every machine in a room refuses the same one, as it goes by the kinds in the chunk |
| two bytes in that chunk's tree | nothing refused, but a second kind of tree in every reader |
| a list for each part of a chunk | only parts of 64 voxels or fewer are always safe, so 64 lists a chunk |

## Where trees meet

- **Two chunks at a border**: each is read by its own list, and only realm numbers are compared. A place never leaves its chunk. A mesh's grid of 27 chunks and
  a border whose chunk went are realm numbers already
- **Coarse lods**: an open node's value is its children's commonest, a place in the same list. It picks the same child as before
- **Models** hold colours of their palette: no list, nothing changes
- **2D** keeps its node of two bytes and its numbers under 256: they are places in its tilemap (2026-12-31)

## The file

```text
mark      4 bytes, so a file from before is told apart
list      how many past air, then each block's ID (its length, 1 byte, and its text)
tree      each node: its place (1 byte), has children (1 byte), as now
sections  as now
```

The list and the tree are written as they are. Read, an ID is found in the realm once a kind. One the realm no longer has is air: its voxels are read as 0. So
`blocks.txt`, `block_table_system` and rewriting every saved chunk go. The files change freely, old ones aren't carried over (decided 2026-12-30: versions
are planned before release). A file from before, or a broken one, must only not crash: every length is checked against what's left of the file, and a chunk
that can't be read is made again from the seed. `ChunkEdits` and packets name blocks by ID already.

## What of step 2 turned back

- `value` is a byte in octree nodes and their functions, the flat node's layout too. Quadtrees follow with 2D
- **Gone**: the `octree_*` checks with a value of 257
- **Stay**: a node of 16 bytes, an edit of 300 then 44 over it, stone 1 beside water 257 in both meshers (`wide_voxel_faces`, `wide_voxel_gpu`), the tables' realm
  of 300. The two chunks' trees are the same byte, only their lists tell stone from water

## The small nodes after it

Decided 2026-12-30, built 2026-12-31 as steps 10 and 11. Light's, bones' and models' trees go the same way: every tree's node is one `octree_node`.

- **A node is 8 bytes**: a value, or the address of what's under it, never both. Its lowest 2 bits say which, as an address from malloc has them free.
  [nodes.c](../../src/collections/octrees/dat/nodes.c) draws each kind bit by bit
- **The last two levels are 64 bytes in one piece**, 4 x 4 x 4 voxels of a byte each. No nodes for single voxels, nor for the eights over them
- **A reader gets a node by value** and asks it for a child. An eight of single voxels is handed out as a node that points to its bytes, one that's alike as a leaf
- **A coarse lod's value** is kept beside a node's children. An eight has no room for its own: it's worked out as it's read, the commonest of the 8
- **A chunk is generated from nothing.** Opening a coarse leaf keeps its value in all 64 voxels, where the old way left air in seven of its eight. So land made finer
  over its coarser self kept blocks where it's now air (tst `landfill_refine_step`), and landfill clears its chunk first

**Bytes**, the chunks of three worlds loaded and walked through, both counted from the same voxels (malloc's share left out):

| A chunk's tree | Nodes of 16 | Of 8 |
|---|---|---|
| at full detail, 16 a side | 5125 to 6249 | 799 to 896 |
| a lod coarser | 1045 to 1265 | 169 to 225 |
| all of them, every lod | 797 to 1221 | 134 to 193 |
| nothing alike in it | 74.9 KB | 5.3 KB |

**Time**, five turns on the graphics card on a quiet machine, the middle, before all three commits and after:

| | Before | After |
|---|---|---|
| a chunk's grid at full detail | | 60 in a hundred less |
| light's grids | | 25 to 70 less |
| a chunk's materials | | 42 less |
| block models spawned, removed | | 13, 12 less |
| 256 blocks hit first | | 10 less |
| a voxel read | | 10 less |
| a frame of the game streaming, a step | 1.624 ms | 1.594 |
| its threads | 1.082 ms | 1.099 |
| a frame standing still, its threads | 0.169 ms | 0.165 |
| a world meshed | 55.4 ms | 59.0, 6 more |
| a chunk's grid a lod coarser, two coarser | 0.85, 0.15 us | 4.1, 0.85 |

- The last two are the eights' coarse value, worked out at each read. A coarse chunk's mesh pays it, a game's frame doesn't show it

## The links beside the tree

A voxel with an entity (a plant, a door, a torch, a block being broken) had it in its node, where the pointer to its children goes, and a type byte told the two
apart. The small nodes have room for neither. So the first of their three commits takes the links out:

```c
zoxc_hashmap(VoxelLinks, byte3);    // on a chunk: the entity of each voxel that has one, by its place

entity chunk_voxel_link(ecs* world, entity chunk, byte3 position);              // 0: none
void chunk_voxel_set_link(ecs* world, entity chunk, byte3 position, entity e);
void chunk_voxel_unlink(ecs* world, entity chunk, byte3 position);              // its entity stays alive
```

- **Made at a chunk's first link**, so a chunk without one has a pointer that is NULL. It goes when the chunk's block voxes do, as it's streamed out
- **Its lock is the tree's**, `VoxelNodeLock`. The three functions take it, whoever holds it already uses the table's own functions
- **The tree knows nothing of it**: an edit beside a link, a tree reduced or a coarser lod leave it. A node's pointer is its children and nothing else, so its type
  byte is gone, and the type's place that every octree function was handed
- **Who goes over all of them** (streaming out, lods, hiding, a voxel cleared) reads the table and not the chunk's whole tree
- **A copy of a chunk** would get a table of its own with the same entities in it. Nothing copies one

**A table was here before**, by place too (`BlockSpawns`, until 2024-08-09), and went for being slow and leaking. What was wrong was round it: spawning looked up
every place of a chunk, air too, a walk read only the first of each bucket, it was never freed whole, nothing locked it and an edit left its links behind.
Now a link is looked for only where a block has a model, and it goes with its block, its chunk or its entity's end.

**How many**: over three worlds 93 in a hundred of 1519 chunks have no link. The rest hold 10 as a rule, 117 at the most. So it has 16 buckets.

| With malloc's share | In the tree | In the table |
|---|---|---|
| no link | 0 | 8, the pointer |
| 10 links | 320 | 552 |
| 117 links | 3744 | 3976 |
| the average chunk of those worlds | 36 | 61 |

A plain list would be about 45 there: 24 bytes on every chunk and 16 a link, all of it looked through to find one.

**Time**, six to ten turns against links in the tree, on the graphics card, least and middle:

| | In the tree | In the table |
|---|---|---|
| a link found, 4 in the chunk | 35, 37 ns | 30, 31 |
| 256 in it | 39, 40 | 43, 45 |
| looked for, then linked, 256 in it | 71, 75 | 107, 114 |
| all 256 gone over | 2.0, 2.2 us | 0.6, 0.6 |
| 768 models placed and spawned | 20.5, 21.7 ms | 21.1, 22.2 |
| the same removed | 31.5, 33.7 ms | 31.8, 33.3 |
| a frame of the game streaming, average and slowest (middle) | 11.18, 69.8 ms | 11.16, 68.2 |

- A plant's link costs 35 ns more to make, once as it spawns, where spawning one takes about 27 thousand
- Without the type to look at, a chunk's grid at full detail is filled in 3 us and not 14, a lod coarser in 1.04 and not 0.89
- The opengl build says 20 in a hundred more for spawning those 768. That is `water_flow_edits_system`, which reads no voxel and is the same instructions in both, at another address

## The list holds blocks

Built 2026-12-31, step 8. A chunk's list has the block entity of each kind it holds, not the realm's number for it:

```text
voxel (a byte)  >  its chunk's list (ChunkBlocks)  >  the block  >  what it is, drops, glows, its tile, its ID
```

- **No number says which block it is.** So a realm has no limit, none is given out again as blocks change, and `block_index_max` goes
- **`chunk_voxel` gives a block, `set_chunk_voxel` takes one**, 0 is air. An edit in the queue, a ray's hit and a generator's block are the same
- **A list and not a hash table**: a voxel is already a place in it, so it's one read
- **`BlockIndex` becomes `TilemapIndex`**, with the tilemap in textures: where its tiles are, given to blocks with cube faces alone. A byte, so 255 looks,
  as many blocks as you like. A block that is a model needs none. 2D's tiles keep theirs, theirs is a tilemap's too
- **What was looked up by number** (`link_table`: does it stop light, is it a liquid) is asked by block. A block asked twice in a job is remembered, as now
- **A mesh's grid** mixes 27 chunks, so it has a list of its own: each chunk's places are turned into the grid's as they're filled in. It's what the graphics card's
  grid does already ([step 5](#steps)), so that one takes the list as it is and looks for nothing
- **What it takes**: 6 bytes more a kind in a chunk's list. 1 or 2 kinds as a rule, 5 at full detail: 6 to 30 bytes a chunk
- **A block that's deleted** while a chunk holds it reads as air

In this order, each its own commit, light and meshing timed before and after:

1. **The file with its list** (step 7), so a saved chunk knows IDs and no numbers
2. **The grid's own list**, still of numbers. Nothing changes in what's drawn
3. **Blocks in the list**: readers, writers, edits, tables
4. **The name**: `TilemapIndex`, moved to where the tilemap is

## Steps

1. **Tables by the realm's length**, asked as a block is met. Built: a chunk's materials 2.8 to 1.0 us, no cost goes up with the realm
2. **Two bytes in a node**. Built, turned back by step 6. No difference measured
3. **What carries a voxel**: edits, rays, places to build, generators. Built, the least within 4 in a hundred
4. **The cpu's grid**. Built, the least within 5 in a hundred
5. **The gpu's grid, with a list of its own.** Built. It went up at two bytes a cell at first, twice what it was: not wanted (2026-12-30). Now the blocks met in
   a mesh's cells, the chunk's and its border's, are listed once, air first, and a cell is a place in that list
   ([grid_pack.c](../../src/meshing/meshing3/fun/grid_pack.c)): 4 bits up to 16 kinds, 8 up to 256, and past that 16 without a list, so nothing is ever refused.
   One function packs it, one line of the shader reads every width
   - **It fits**: over three loaded worlds flown over, 99.9 in a hundred of 378 thousand grids sent are in 4 bits (99 at full detail). A grid at full detail holds 5 kinds as a rule, 32 at the most (a town)
   - **Bytes**: a full detail grid 2976 (middle; 95th 2996, most 6000) for 11664 before and 5832 as bytes, all depths together 30 in a hundred of before
   - **A mesh** costs the same on the card, with memory of its own or shared (within 4 in a hundred). Packing one at full detail takes a
     worker 3 to 5 us, the grid's fill takes about 90. A list of 256 takes 11
   - **Opengl in software** stays 7 to 26 in a hundred dearer a mesh, by its depth. It isn't the bytes: it's looking up in a buffer what a block is, where a
     table of 256 was in the program. Measured with that one lookup taken out, which is where these numbers come from. The card measured doesn't show it
6. **The list**, in two commits. First everyone goes through `chunk_voxel` and `set_chunk_voxel`, which do as before: a big change that changes nothing.
   Built: three seeds' loaded worlds are the same chunk for chunk, but for the few blocks of a town that differ run to run before it too. A mesh, its
   smooth light, its materials and a light's step cost no more (least and middle, six turns). Then
   the list and the byte behind them. Tests: `chunk_blocks`, `chunk_blocks_full`, `chunk_blocks_workers`, `block_full_kept`
   - **Same worlds**: three seeds, chunk for chunk, but for the same few blocks of a town
   - **Time**, 17 turns before the first half, between and after. The second half is within 5 in a hundred of the first by the least: bodies, rays, the heat map, edits,
     loading. A step of streaming has the same middle, its least is 7 more. Both halves together cost a ray up to 6 more. A chunk's materials take 0.96 us, 0.89
     and 0.83 before: a look in the list at each node
   - **Bytes**: a chunk of the three worlds is 1155 in its tree (64 to 78 nodes of 16) and 28 more for its list, 24 of them the component. At full detail 5800 and 29
7. **Files with their list**. Built: a file says its blocks by ID, `blocks.txt` and the rewriting of saved chunks are gone. Tests: `block_shifts`, `block_gone`,
   `chunk_file_cut`
8. **A chunk's list holds the blocks themselves**, and `BlockIndex` is only a place in the tilemap, `TilemapIndex`. Built ([above](#the-list-holds-blocks)). Tests: `block_deleted`, `realm_blocks_long`, `entity_table`
9. **`ChunkEdits`** and a room. They hold the block and are sent by its ID, so nothing had to change. Proven with realms of 300 blocks in another order each. Test: `network_edits_long`
10. **The smallest voxels by eight**, and
11. **a node of 8 bytes**, together in three commits: the links out of the tree, everyone reads a node by value, the node itself. Built ([above](#the-small-nodes-after-it)).
   Tests: `voxel_links`, `voxel_links_workers`, `vode_links_unload`, `vode_links_stream`, `octree_kinds`, `landfill_refine_step`, `block_health_stress`. Timed by `perf_voxel_nodes`, `perf_block_health`

## To measure, before and after step 6

An optimised build in turns, least, middle and slowest. More than 5 in a hundred is looked into first.

| What | Where |
|---|---|
| a mesh, its smooth light, materials, a flood step | `perf_realm_blocks`, `perf_meshing`, `perf_lights` |
| bodies, rays, the heat map, edits | `perf_voxel_bodies`, `perf_voxel_rays`, `perf_navi_octree`, `perf_vode_edits` |
| generating and flying | `perf_terrain`. Landfill, which looks a block up at every voxel, by its own time in it |
| its list's bytes | counted over a loaded world |
| a mesh by opengl on a real card | `perf_gpu_mesh`, step 5 was measured on one by vulkan only |

