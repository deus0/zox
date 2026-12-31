# Chunks2: 2D Worlds

Worlds of tiles seen from the side or above: how they're kept, drawn, streamed and gone into. [Chunks3](chunks3.md) is the same for voxels.
[Zixel](https://github.com/deus0/zixel) uses all of it.

| Folder | What it does |
|---|---|
| [src/chunks/chunks2](../../src/chunks/chunks2) | the tiles: `Chunk2`, a quadtree of 32 x 32 (`TileNode`), its place, its neighbours |
| [src/blocks/blocks2](../../src/blocks/blocks2) | what a tile is: a realm's `Block2`s, their looks, the tilemap |
| [src/meshing/meshing2](../../src/meshing/meshing2) | tiles and liquids as meshes ([meshing.md](meshing.md#meshing2)) |
| [src/terrains/chunks2](../../src/terrains/chunks2) | terrains: bodies on tiles ([physics.md](physics.md#tiles)), streaming, backdrops, water, scenery |
| [src/sky/sky2](../../src/sky/sky2) | the sky behind it and its clouds ([sky.md](sky.md)) |

## Entities

```
realm
 ├─ Block2 (dirt, water..)
 ├─ tilemap                    its solid blocks' pictures
 ├─ Cloud
 └─ terrain                    Chunk2Parent
     ├─ material (solid)       shader, texture (MeshTextureLink), PictureDepth, Haze
     ├─ material (liquid)      its own shader and texture, its block (BlockLink)
     ├─ Chunk2
     │   └─ ChunkMaterial      one for each of the terrain's materials, its MaterialLink
     │       └─ mesh           one a RenderDepth, ActiveMesh the one shown
     └─ backdrop               a Chunk2Parent too, its StreamLink the terrain
```

It's chunks3's shape: chunk, material, mesh. What differs is that a material here holds all of how its tiles are drawn: meshes link to it, and
nothing is copied to them. A new liquid is a block and a material, with no code of its own to draw it.

One mesh a material is made so far, at full depth. A view that zooms far out would add coarser ones beside it, by `RenderDepth`, as chunks3 does.

## Making one

```c
const entity terrain = spawn_chunk2_parent(world, realm);
set_terrain2_streamed(world, terrain, rows, tile_at);       // made as it's come to, tile_at its rule
const entity atlas = spawn_tilemap2(world, realm);
mesh_chunk2_liquid(world, terrain, water);                  // a block of spawn_block2_liquid, before the next
mesh_chunk2_parent(world, terrain, atlas, tile_scale);
set_streamer2(world, character, terrain, reach);            // who it's made round
```

Its chunks are meshed as they come: `chunk2_mesh_spawn_system` gives each its materials (`Chunk2Meshed`), and a tile changed queues them again
(`GenerateTileMesh2`). `get_chunk2_mesh` finds a chunk's mesh.

## Water

- `spawn_block2_liquid` makes a block that's gone into and seen past (`BlockMaterial` liquid, `BlockCollider` air), its texture the animated water's
- Drawn by `build_liquid_mesh2`: runs down a column, those alike beside each other one quad. A corner knows how deep it is, so the shader draws the
  waves at the top and darkens it further down. It's drawn over who's in it, after all that's drawn whole
- Water goes a quarter of a tile in behind the ground beside it, so a tile's cut corner shows water, not sky
- `inside_block2_system` keeps the block a body's middle is in (`InsideBlock`, `InsideBlockPosition`), and adds `InsideBlockDirty` when it's another, as
  3D's does. From there one observer sets `InWater`, and another on `InWater` splashes if it fell in fast (`eve/water.c`)
- Swimming is [water.md](../features/water.md#in-2d)'s

## Backdrops

`spawn_backdrop2(world, terrain, rows, tile_at)` is a second terrain with a rule of its own, made round whoever its terrain is made round.
`mesh_backdrop2` draws it `depth` units behind the ground, so the view itself makes it smaller and slower, with a haze of the sky's colour over it.
Nothing touches it. It's the terrain's child, so a realm still has one terrain of its own and both go together.

A row `depth` back is seen `(view + depth) / view` times as wide, `view` from the camera to the ground: its reach has to cover that.

## Tests

| Test | What it checks |
|---|---|
| `tile_mesh2`, `tile_looks` | tiles as quads; their looks by what's beside them, over chunks' sides, meshed again when a tile changes |
| `liquid_mesh2` | a pool covered once, how deep it is, its lips in the rock, going on under another chunk |
| `tile_collision`, `chunk2_links` | bodies on tiles; the chunk each is in |
| `tile_water` | in and out of water, over a chunk's side, its splash |
| `swim2` | sinking, a stroke, where it can leap out |
| `backdrop2` | a backdrop streams with its terrain and goes with it |
| `clouds2` | a realm's clouds: as asked, the same by seed, wrapping round who plays |

`zixel_water` and `zixel_stream` are zixel's own, in play.

## Not yet

- Flowing water, and lakes higher than the sea: a game's rule can put water anywhere, nothing moves it
- How deep water is goes on into the chunk above and no further, so it stops darkening there
- Coarser meshes for a view far out
