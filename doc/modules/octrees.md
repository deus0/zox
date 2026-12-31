# Octrees

How voxels, lights, sides and bones are stored, what reads and writes them, what they cost, and what's worth
changing. Measured 2026-11-15 (see "Cost").

Code: the `octrees` module, [src/collections/octrees](../../src/collections/octrees) (imported by Collections, no systems:
the generic functions in fun/, no world needed, the component macros in com/), the types in
[chunks3/com](../../src/chunks/chunks3/com) and [lights3/com](../../src/lights/lights3/com). Tests:
`bash bsh/tst.sh octree_basics` and the other `octree_*` tests ([src/collections/octrees/tst](../../src/collections/octrees/tst/_.c)), pure
logic, and `octree_components` for the flecs hooks (ctor, copy, clone, table moves, delete, the heap checked).

## A node

Every tree's is an `octree_node` of 8 bytes, `VoxelNode` is another name for it. It's one of these, and
[nodes.c](../../src/collections/octrees/dat/nodes.c) draws them bit by bit:

| Kind | What it is | Takes |
|---|---|---|
| leaf | one value for its whole cube. All zeros is air | nothing more |
| open | points to 8 nodes and its own value | 72 bytes |
| voxels | points to its last two levels, 4 x 4 x 4 voxels, a byte each, and its own value | 72 bytes |
| eight | 2 x 2 x 2 of those voxels, handed to who asks for a child. Never stored | |

So single voxels are no nodes. A chunk of 16 a side with nothing alike in it is about 5 KB (tst `octree_kinds`).

- **Only the octrees' own functions know the kinds** (fun/). Everyone else gets a node by value and asks: `octree_value(node)`,
  `octree_is_open(node)`, `octree_child(node, i)`. A walk:

  ```c
  static int count_solid(octree_node node) {
      int count = !octree_is_open(node) && octree_value(node);
      for (byte i = 0; octree_is_open(node) && i < octree_length; i++) {
          count += count_solid(octree_child(node, i));
      }
      return count;
  }
  ```

- A pointer to one is a tree's root, a component. What it holds is read under the tree's lock (Threads), and a node taken by value is good only as
  long as the lock is held: its children aren't copied with it
- `value` is a byte in every type. In a chunk it is a place in the `ChunkBlocks` list beside its tree, of the blocks the
  chunk holds ([chunk_voxels.c](../../src/chunks/chunks3/fun/chunk_voxels.c)): read by `chunk_voxel`, written by
  `set_chunk_voxel`. A 2D `TileNode` still holds two bytes ([unlimited_blocks.md](../plans/unlimited_blocks.md)).
- A node's 8 children are in x | y << 1 | z << 2 order (`byte3_octree_array_index`). An edit makes one kind another by itself: a leaf opens, 8 leaves
  become 64 voxels, and 64 voxels become nodes if something is set deeper than they are.
- 8 voxels that are alike are handed out as a leaf, reduced or not.
- An entity at a voxel (a block vox, a door) isn't in the tree: a chunk's `VoxelLinks` finds it by its place
  ([voxel_links.c](../../src/chunks/chunks3/fun/voxel_links.c), [why a table](../plans/unlimited_blocks.md#the-links-beside-the-tree)).
- An eight has no room for a value of its own: it's their commonest, air only when all are, worked out as it's read. Another open node's own `value` is what it had when it opened, unless a pass rewrote it:
  `optimize_octree_node` sets parents to their children's most common value (their lod value, air never wins for
  voxels so thin things stay visible), light trees read the max of the leaves instead (`octree_max_leaf_value`).
  **Never trust an open node's value without knowing which pass ran**: the bone weights read stale ones at lower lods
  (fixed with `bone_parts_most`, 2026-11-15).

## Types

| Type | Holds | Default |
|---|---|---|
| `VoxelNode` | a chunk's or model's block ids | 0 (air) |
| `LightOctree` | light levels | `darklight` |
| `BoneNode` | which body part a voxel came from (doc/features/skeletons.md) | 0 |
| `ActiveOctree` | what's switched on (a door open, a gravity cube on), saved, doc/modules/blocks.md | 0 (off) |
| `GravityOctree` | where gravity pulls (terrain/gravity, doc/modules/physics.md) | 0 (the realm's) |
| `NaviOctree` | how good it is to walk there, for npcs (ai/navi, doc/modules/navi.md) | 255 (not worked out) |

`zoxc_octree(T, default)` ([com/octree.c](../../src/collections/octrees/com/octree.c))
makes the component with its hooks (the tree is freed on remove, cloned on copy, moved on move) and every type's
typed functions ([com/typed.c](../../src/collections/octrees/com/typed.c), one line wrappers), which take a root:
`create_T`, `collapse_T`, `clone_T`, `move_T`, `get_T`, `getv_T`, `set_T`, `reduce_T`, neighbour reads, `validate_T`, `dump_T`,
`count_nodes_T`. One extra a type adds when it needs it: `create_octree_optimizer(T, skip_air)`.
`zox_octree_functions` alone gives the functions without a component, for tests.
Every typed function takes `(root, depth, position)` in that order (`get_T`, `getv_T`, `set_T`).

Debug: `debug_octree` ([geometry/lines/lines3/fun/octree.c](../../src/geometry/lines/lines3/fun/octree.c)) draws any type as line cubes,
a plain function given a root, a colour function, the value to leave out and, for
lights, the chunk's voxels to skip solids (tst octree_debug). The lights' and gravity's gizmos use it.
`octree_validate` ([fun/debug.c](../../src/collections/octrees/fun/debug.c), `validate_T(node, depth)`) counts a tree's broken
invariants (children below its depth, unaligned
children) and logs the first 8; the octree tests run it on every tree they compare. `octree_dump` / `dump_T` logs a
tree a node a line.

## Reading and writing

- `get_T(root, depth, position)` ([root.c](../../src/collections/octrees/fun/root.c)): the node there by value, or the closed one over it, which
  answers for it. Air without a tree or outside it. `getv_T`: its value. Up to `depth` pointer hops.
- `set_T`: opens down to the depth and sets the value, 1 if it's set. What it opens takes its parent's value, `set_clean_T`'s is 0.
- `get_neighbor_T(root, neighbors, dir, position, depth, &beside)`: the node beside one, past the edge from the neighbour's tree; 0 with no neighbour there.
- `octree_getv_nearby` reads across a chunk's edge from its neighbour's tree; with `leaf_max` a coarse
  lod reading a detailed tree gets its leaves' max.
- **Built from below**: `octree_leaf(value)`, `octree_join(kids, value)` (an open node of 8 made before, theirs from then on), `octree_filled(value, depth)`.
  No node is opened first and then written into.
- After a batch of writes: `reduce` (8 equal closed children collapse into their parent), `optimize` (parents get lod
  values), or both in one pass (`optimize_reduce_octree_node`).
- `octree_fill_grid` (root.c): a tree's voxels at a depth into a flat grid, a byte a cell, or two by a table of what each byte stands for, clipped to the grid (a
  neighbour's border slab costs only that slab), `leaf_max` for lights. For systems that read most of a tree.
- `octree_from_grid` (root.c): the other way, a closed tree built from such a grid in one pass, fully reduced (a
  uniform cube a leaf); `high` bounds the data, cubes past it 0 leaves unread. For systems that write most of a tree:
  a body's combine places into a grid and builds its voxels and bones once (tst `octree_from_grid`).
- [flatten.c](../../src/collections/octrees/fun/flatten.c): the tree as one array of uints (value in 16 bits, which 8 are its children in
  16), the layout a gpu shader reads (doc/features/gpu_meshing.md), breadth first.

## Threads

A tree is read and written from worker threads (generation, sides, lights, meshing, the body merge). Each tree
entity has a `VoxelNodeLock`, shared by its readers and taken alone by a writer; a system takes its own and its
neighbours' in address order so two chunks never wait on each other. The rules and helpers are in
[thread_safety.md](../engine/thread_safety.md).

A neighbour link must be a chunk: one that wasn't left the lock unset and crashed (fixed 2026-11-15, the cause was flecs reviving a deleted id, doc/flecs/patches.md).

## Cost

Flying at Far 8 on the 780M, an -O3 build with tests, fixed seed, every thread sampled (`ZOX_SAMPLE_ALL`,
doc/engine/commands.md):

- (2026-11-15, before the grid replaced the sides) Octree work is about 8% of the cpu: `chunk_sides_system` 8.2% with `build_sides_dig` 3.4% inside it,
  `flood_light` 1.6%. Nothing else from the octrees was in the top 30 functions.
- About 25% is flecs walking queries on 16 workers, the frames over 25ms are the gpu swap and merges
  (doc/todo/refactors.md, Optimizations). So the octrees are not what limits flying today.
- Memory: 8 bytes a node, 72 (80 with malloc's share) for 8 of them or for 64 voxels;
  terrain reduces well (uniform stone and air collapse), a noisy surface chunk doesn't.
- A read is `depth` dependent loads (a cache miss each when cold). Systems that read every voxel of a tree
  (meshing a model, the bone weights) flatten to a grid first: the bone weights went from 31-36ms a body to 6.4ms
  that way.

## What's worth doing

Option 1 is under way (picked). Options 2 to 4 change the architecture and are undecided,
so they're research notes, not plans; each would need its own doc/plans doc and measurements first.

1. **Dig with the tree, not into it** (picked 2026-11-15). Where the per voxel reads are, by
   their share of the cpu flying: smooth lights 4.6% (`build_smooth_lights_system`, `smooth_face_lights`,
   `zox_apply_smooth_lights`), the light flood 5% (`light_flood_system`, `flood_light`: a flood fill, 3 walks and
   2-3 locks a step, capped at 256 steps a run), then small ones (vox_texture.c, combine.c, ground.c, the
   collisions). Done: smooth lights read a face's 3 x 3 lights and 4 solids once (13 reads a face, was 21), from a
   grid: a chunk's lights and voxels at the mesh's depth with a voxel of border from its 26 neighbours, flattened
   once a mesh (`octree_fill_grid` in root.c, `smooth_grid_fill`), one lock a tree instead of one a read.
   `build_smooth_lights_system` went from 2.6% to 1.8% of the cpu flying (one sampled run each, with
   `smooth_face_lights` and `zox_apply_smooth_lights` inside it); tst smooth_lights and lod_lights compare the
   grid with the trees for every face. Next: the flood on a grid (it writes too, so the grid has to be written
   back), then the small ones.
   General rule: the mesh builders read a flattened grid (the sides walk, `build_sides_dig`, went with the grid,
   2026-11-25); anything still calling `getv_T` per voxel in a loop should recurse or flatten. Find them: grep `getv_` inside triple loops.
2. **Blocks of 8 from a pool.** One malloc per opened node today; a per thread pool of 128 byte blocks would cut
   allocator time in generation and remove fragmentation (the heap grows ~22mb a game, bugs.md). Measure
   malloc's share in generation first (`ZOX_SAMPLE_ALL`, look for `malloc` and `_int_malloc` leaves).
   **The same eight kept once.** Eights that are alike, found by a hash of their values, are one that all their nodes point to, in place of a new
   one each: ground, walls and water's edge repeat the same few. To solve: a shared one is never written,
   an edit makes its node one of its own or finds the one it now is. Many workers look them up at once, and one is freed only once nobody points to it.
   Count first how many eights of real chunks are alike.
3. **A tree in one array.** A 32 bit child index into it instead of a pointer makes a
   tree one allocation (free is one call, a copy is a memcpy, the gpu layout for free: flatten.c is nearly this).
   Only the octrees' own functions would change, but the locks need care.
4. **Sides without a tree.** Done (2026-11-25): `SidesOctree` is gone, faces come from a voxel grid
   (meshing3/sys/build_grid.c).

For larger draw distances the count of chunks matters more than a chunk's tree: see next.md
"Tests" for the 100k chunk stress test (event tags against a byte state).
