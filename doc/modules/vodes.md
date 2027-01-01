# Vodes

Voxel entities: entities that stand in for, or sit in, a chunk's voxels. Block voxes (grass, beds, doors, chests),
a hit block's health and its cracks.

- Module: [src/vodes](../../src/vodes): [vodes3](../../src/vodes/vodes3) (block voxes, block health, cracks),
  [doors](../../src/vodes/doors), [beds](../../src/vodes/beds), [chests](../../src/vodes/chests),
  [signs](../../src/vodes/signs) ([signs.md](../features/signs.md)), [wares](../../src/vodes/wares),
  [activations](../../src/vodes/activations) (using a block), its settings in [set/_.c](../../src/vodes/set/_.c)
- Where a placed block's data lives (its voxel, `BlockDatas`, its entity): [blocks.md](blocks.md)
- The cracks' data and textures: [textures/fun/crack.c](../../src/textures/fun/crack.c); a crack vox's frames:
  [models/fun/crack.c](../../src/models/fun/crack.c)

## The parts

| Part | What | Code, lines |
|---|---|---|
| [vodes3](../../src/vodes/vodes3) | block voxes spawned, lit, shown and let go; one of a kind up close; health, cracks, smashing, fire | 2370 |
| [chests](../../src/vodes/chests) | the lid, its window, its loot | 610 |
| [wares](../../src/vodes/wares) | what lies on a display for sale, taken, carried and paid for | 604 |
| [signs](../../src/vodes/signs) | words on a board or a side | 320 |
| [beds](../../src/vodes/beds) | sleeping, waking, the respawn point | 310 |
| [doors](../../src/vodes/doors) | opening, the swing about a hinge | 250 |
| [activations](../../src/vodes/activations) | a right click on a block, by its kind | 90 |

About 4,300 lines and 4,800 more of tests and tools (2026-12-26). `bash bsh/stats/module.sh vodes` counts it now.

## Block voxes

A block with a model of its own (grass, a bed, a door, vines) is drawn by an entity, not its chunk's mesh: its block's
`BlockModel` isn't a cube, its `BlockMaterial` none, so the chunk meshes no faces for it. The voxel is still the truth: the
entity only shows it, and nothing on it is saved.

### From a voxel to a picture

1. **Can it?** `can_have_vodes_system` tags a chunk `CanVodes` while it's at full detail.
2. **Spawn**: `vodes_spawn_system` walks the chunk's octree. Each voxel whose block has a `BlockPrefabLink` and no entity yet
   gets one (`spawned_block_vox`). Two new chunks a frame, the rest wait; a chunk that changed goes at once.
3. **Which model**: the block's `ModelLink` is a model, or a group of variants (`ModelGroup`): `block_vox_model` picks one
   by the place, so it's the same one each time.
4. **Which way**: from the voxel's block data ([blocks.md](blocks.md#blockdatas)). Furniture and doors face a direction,
   a clinging block (`BlockClinging`: vines) turns its back to the side it holds.
5. **Drawn**: it links its model's mesh at its level of detail (`InstanceLink`), and every one of the same mesh is one
   instanced draw (`vox_instance_render_system`). `vodes_lod_system` sets a coarser mesh as the chunk gets further.
6. **Changed or gone**: its voxel turned to air (`vodes_remove_system`), or its chunk past full detail
   (`vodes_despawn_system`).

What a block's prefab is decides what its entity is:

| Prefab | Entity | For |
|---|---|---|
| `prefab_block_vox_instanced` (`RendererInstance`) | shares its model's meshes, drawn together | all of them |
| `prefab_block_vox` (`BlockVox`) | a clone of its model with a mesh of its own (`CloneVox`, `clone_vox_system`) | none today: a crack vox is made so (`spawn_block_vox`) |
| `WorldBlock` | no model, only an entity at the voxel | a dungeon's core |

- **Linked** from its voxel (its chunk's `VoxelLinks`, `chunk_voxel_link`), a child of its chunk (non fragmenting), its place in it
  `VoxelLocalPosition`, its block `BlockLink`
- **Lit** like the terrain round it: `Brightness` (the sky's light) and `BlockBrightness` (blocks'), the brightest of
  its own voxel and its 6 sides (`set_block_vox_brightness`), again when its chunk's lights change
  (`block_vox_lights_system`, `relight_block_voxes`, its neighbours' too)
- **Faded** in as it spawns (`MeshFade`, rendering's `mesh_fade_system`); streamed out it lets go of its voxel at once
  and fades out under its chunk, deleted once hidden (`vode_fade_out`: `MeshFadeOut`, `DestroyInTime`). Loaded again
  first, the same one is linked again and fades back in from where it was (`vode_fade_back`); its chunk deleted (a
  teleport) takes it at once
- **Animated** (`ModelAnimated`, a gravity cube): `vode_animate_system` shows the frame for the time, switched on or off by its
  voxel's active bit
- **Another module's part** (a door's hinge, a chest's lid) starts from an observer on `BlockSpawned`, there for one frame
- The test level has none (`zox_tst_level_vodes`), the debug setting No Vodes turns them off

### Its systems

| System | Phase | Runs for |
|---|---|---|
| `can_have_vodes_system` | update | a chunk at a new level of detail (`ChunkLodDirty`) |
| `vodes_spawn_system` | spawn, main thread | chunks with `CanVodes`, new or changed |
| `vodes_remove_system` | octree write | a chunk changed (`VoxelNodePostDirty`) |
| `vodes_despawn_system` | octree write | `DespawnVodes` |
| `vodes_lod_system` | update | `UpdateVodesLod`, its distance or Block Res changed |
| `vodes_unique_system` | spawn, main thread | `UpdateVodesUnique`, two models a frame |
| `vode_unique_show_system` | update | `UniqueModelNew`, once meshed |
| `block_vox_lights_system` | update | a chunk's lights changed (`LightOctreeUpdate`) |
| `vode_animate_system` | update | `ModelAnimated` |
| `block_damage_queue_system` | spawn, main thread | hits waiting (`BlockDamageQueue`) |

A chunk that nothing happens to costs a check of its tags.

### What it costs

Measured 2026-12-26 in release on the desktop's gpu, Vulkan, 1280x720:

| What | Number |
|---|---|
| spawning 1,000 instanced ones of one mesh | 0.32 ms, 4,000 in 1.1 ms |
| deleting 1,000 | 0.83 ms, 4,000 in 3 ms |
| drawing them, the cpu's side | 0.06 ms for 1,000, 0.29 ms for 4,000 |
| `vodes_spawn_system` in a played game | 0.01 to 0.02 ms a frame ([profile.md](../stats/profile.md)) |
| the main menu's halls, 628 vines and bones each its own model | 360 fps average, 90 at its lowest low |

- One mesh for many is one draw (1,024 instances a call); a model of its own is a mesh and a draw each
- Vertices are what the gpu pays: 1,000 of an 8,480 triangle model take 6 ms, so a level of detail matters more than a count
- Again: `bash bsh/tst.sh vox_instances_stress --gpu --vulkan --release`

## A right click on one (activations)

`block_activate_system` takes the block the ray is on, in reach, the frame `TriggerActionB` starts, and `block_use` does what
its kind's tag says (`block_use_kind` has the list). `block_use_aimed` says whether a use is a block's, so that it talks to no one
as well (controllers' `player_talk_system`, tst `talk_aim`):

| Tag | Does |
|---|---|
| `BlockDoor` | `door_toggle`: every part's active bit, its light let through or shut out, its vode swings |
| `BlockBed` | `character_sleep` |
| `BlockChest` | `chest_use` |
| `BlockSign` `BlockSignMounted` | its words changed |
| `BlockGravity` | switched on or off, the field round it worked out again |

It runs on a worker: block data is written under its chunk's lock, what spawns (a window, a sound) waits for the main thread
behind a tag. A new kind of usable block is a tag, a line here and a module of its own.

## Doors

A door is a 1 x 2 x 1 block, its base and a filler over it. Open or shut is its bit in the chunk's `ActiveOctree`, saved, and
terrain collisions skip an open one.

- `door_on_spawned` keeps where it rests, its turn and its hinge, and has it already swung if it's open
- `door_swing_system` eases `DoorSwing` to `DoorOpen` in 0.4 seconds, a quarter turn about the hinge. Mid swing it's wider than
  its cell, so it's moved back into it (`door_into_cell`)
- Open all the way it has no collider (`CollisionDisabled`)

## Beds

- `Sleeping` on a character (`on_sleeping`): it climbs on (`SleepMotion`), lies on its back with its head on the pillow and keeps still.
  A player's eyes close and a window with "Wake" shows
- `Waking` (the button, dying) stands it beside the bed, on ground with room for it if there's any
- A bed is a player's respawn point (`HomePosition`), and it heals faster asleep

## Wares

A ware (`Ware`) is an item for sale lying on a display block, its vode's child, so it comes and goes with it. It's no pickup: touching it
takes nothing.

- A `BlockDisplayStand` has one place, a `BlockDisplayShelf` two, a board each (`block_ware_places`). `spawn_ware` lays an item there, as
  big as fits, a staff on its side. Its `ItemLink` is the realm's item, its `Quantity` how many, its `ChildIndex` its place
- A place that's sold is a bit of the block's active byte (`ware_sold`), saved with its chunk as a door's is, so it needs no store
- `ware_light_system` (update) lights its mesh (`WareMesh`) as its display is lit

A shop stocks its displays ([towns/sys/stock.c](../../src/towns/sys/stock.c)): a display's vode spawned gets `StockDisplay`, and
`shop_stock_system` (spawn, main thread) puts wares on it once their models are meshed, each a `ShopLink` to its shop.

- They come from the realm's loot group with the `ShopLoot` tag ([loot](items.md)), by the shop's seed and the block's place. No such
  group, empty shelves
- Shelves take the group's loots in turn, so as many places in a row as it has loots show one of each. A loot that's an item is always
  that one: what every shop has. A stand has any
- Each roll is made once more for each step the town is settled (`town_settled`), the dearest kept (`item_worth`)

Buying one, from looking to paid ([shops.md](../design/shops.md)):

- `ware_look_system` links a caster (a player's character, a headset's hand) to the ware its ray passes closest to: `WareLook`. Added, the
  ware turns and its name and price hang over it, unlinked it fades and goes (`eve/price.c`, `ins/label.c`)
- A use while it's looked at (`ware_take_system`) links the character to it, `CarryLink` ([actions.md](actions.md)): it's drawn in the hand
  and hidden on its display. The bar dims and a slot beside it has its icon and price (`carry_slot_show`). A use on
  its empty place lets go of it again
- It's still its display's ware, nothing about it is saved. So however the link goes, it's back in its place: a slot of the bar picked, no
  said, death, the game left, or out of its shop (`shop_left_system` in towns). `ware_let_go` is the link's one unlink callback
- `ware_pay` takes the price in the realm's coins, the basest first with change back (`user_pay`), gives the item, marks its place sold
- A merchant's talk is a graph of the realm's (`spawn_ware_dialogue`, the game's lines). Its nodes go on by themselves (`ware_talk_event`):
  `NodeCarries` offers what's carried or greets, `NodePay`, `NodePutBack`. A tavern can use them as they are

## Chests

A chest (`BlockChest`) opens: its lid swings up about its back edge and a "Chest" window shows its items beside the
inventory's. The block's `ModelLink` points to the complete chest model (`block_graph_chest`, in
`models/fun/furniture.c`). Its inventory item uses the same model.

- A placed chest is empty: it goes in with its active bit on, as a looted one. It faces its placer. `BlockFacing` makes placement write the direction to the voxel's block data.
  When the block vox spawns, `chest_on_spawned` records its position, direction and scale for the lid animation.
- The first time it opens, two child voxes clone the complete model. `chest_part_mask_system` keeps voxels at and
  above `chest_lid_y` (9 of 16) for the lid and below it for the body. `ChestLidLink` and `ChestBodyLink` link
  the parts to the block vox, and both use its lighting.
- Once both parts are meshed, they replace the complete model for the swing. `chest_lid_system` moves `ChestSwing`
  toward `ChestOpen` over 0.45 seconds. `chest_lid_pose` eases the rotation around the back edge and lifts the lid
  slightly midway through the swing. The complete model returns when the lid shuts.
- A right click (`block_use`, `chest_use`, from a worker too) puts `ChestUse` on the character; `chest_use_system`
  (main thread) opens it for a player:
	- its contents (`ChestContents`): an entity under its chunk at its voxel, its 16 slots (`ChestSlotsLink`), made the
	  first time it's opened, then its window a frame later (its slots and loot are deferred till then)
	- its loot rolled then into its slots, by its realm's seed and its block, from its own group (`LootLink`), else its block
	  kind's, none is empty ([items.md](items.md#loot)); its block's active bit set (looted, saved with its chunk), so a
	  looted chest gets no more
	- one whose vode is still `Generating` opens once that's done: its group is being found
	- its window (`ChestWindow`, on the screen's left) and the inventory's if it was shut (closed with it,
	  `ChestOpenedInventory`); its lid opened, the door's sound; the player's mouse let go, `movement_lock_chest`,
	  `zox_player_state_looting`
- Items move by the usual clicks (a slot's `DataLink` moved). `chest_window_system` keeps their owners: an item in the
  chest's slots its contents' child, one in the character's slots its character's
- It shuts (`chest_close`) on Escape, its window closed, its character dead or out of reach (4 blocks), or its contents
  gone: its windows popped out, its lid swung shut, the mouse held again, the player playing
- Its contents aren't saved: a chunk unloaded and loaded keeps its looted bit, so an opened chest comes back empty

## A hit block's health

A block has no health until it's hit. `damage_terrain_block` (skills) queues a `BlockDamageUpdate` on its chunk
(`BlockDamageQueue`): its voxel, the damage, where it hit and that face's normal (the cracks start there).
`block_damage_queue_system` takes them:

- First hit: a health entity (`prefab_block_health`, `WorldBlock`) under the chunk at `VoxelLocalPosition`, linked from
  its voxel. Its health and health regen are the realm's stats, instances of the realm's health and of the regen
  linked to it, made as a character's ([stats.md](stats.md), `spawn_block_health`). Its health starts in its block's
  `BlockHealth` range.
- Its regen fills it (`stat_regen_system`, like anyone's): `block_health_regen` is only its regen stat's starting
  value, nothing reads the global after.
- Its health stat's `Dirty` (a hit, or a whole point healed) runs `block_health_event`: its cracks head for the frame
  its health picks (`block_crack_frame_at`), and once full it's removed (`remove_block_health`: its voxel unlinked,
  its stats and cracks with it).
- Health at 0: its voxel set to air (`VoxelNodeQueue`), its cracks let go to play on and pop (`block_crack_break`).
- Each hit throws chips off the face hit, in its block's colour and as bright as it is there, more as it breaks
  (`spawn_block_chips`, [fun/chips.c](../../src/vodes/vodes3/fun/chips.c)), and shakes the gamepad of the player who hit it
  (`BlockDamageUpdate`'s user, [vibration](inputs.md#vibration)). A smashable block throws its own.
- A block vox (grass) keeps its health on itself (`StatValue`), no stats, no cracks.
- `BlockInvinsible` blocks take none (a hard sound).

## Cracks

A hit block's cracks are a grid of its voxels (`VoxCracks`, textures), each the frame it cracks on (255 never),
`(x * length + y) * length + z`. Every frame is in it at once: a voxel shows cracked on a frame at or after its own.

- A hit (`vox_crack_add`) walks over the cube's surface from where it landed, 3 to 5 walks, branching, wrapping round
  its edges and corners onto the next face (`vox_crack_walk`); a walk's voxels crack later the further along, a few a
  frame. One near a crack already showing starts none.
- As its health drops, small cracks open over it, a few each frame, anywhere (`vox_crack_spread`).
- They widen a voxel a frame round their lines (`vox_crack_widen`, worked out when a frame's drawn): only lines on
  the first frame, the whole block black on its last.
- Its last frame (`block_crack_frames` - 1) is only reached as it breaks: alive it heads for at most the one before.
- A new hit changes only frames from the one showing on.

Drawn one of two ways, the Vox Cracks video setting (`block_vox_cracks`), kept by a crack made under it:

| | crack vox (on, the default) | textured cracks (off, the low option) |
|---|---|---|
| what | a vox of its block's own model (`prefab_block_crack`, from `prefab_vox`, a clone via `spawn_block_vox`) in its voxel's place | a see through cube over it (`prefab_block_crack_textured`), its 6 faces tiles of one texture (`cube2_uvs_sides`) |
| a frame | its model's voxels, cracked ones the crack colour, some of its crack lines' voxels gone by its block's `BlockCrumble` (sand most), remeshed (`vox_crack_system`, models) | each pixel the surface voxel under it, black once cracked, clear before (`generate_texture_crack`, `crack_texture_system`) |
| the chunk | leaves the voxel out while it's drawn (below) | draws the block under it |
| broken | plays on to black, then pops: more of it gone each frame (`zox_vox_crack_pop`), then deleted | plays to black, then fades (`FadeOutTime`) |
| drawn by | `vox_render_system`, lit by face (below) | `textured_transparent_render_system`, `textured3_overlay.frag`, after the terrain, blended |

Its shown frame steps a frame at a time towards its target (`ModelFrame` / `ModelFrameTarget`, or `TextureFrame` /
`TextureFrameTarget`), `block_crack_frame_rate` a second, back too as it heals.

## Smashable blocks

Any block kind with `BlockSmash` (one vox, 1 x 1 x 1) opens up as it's hit and falls apart
([fun/smash.c](../../src/vodes/vodes3/fun/smash.c), [sys/smash.c](../../src/vodes/vodes3/sys/smash.c)).
How it plays: [blocks.md](../design/blocks.md).

- Pieces: the model's voxels go to the closest of up to 9 sites, spread by a seed (the block's place). The gaps follow
  the borders between them ([models/fun/gaps.c](../../src/models/fun/gaps.c), pure), so what breaks off is what they drew.
- Hit: the vode stays, and gets its health and regen, where it was hit (`SmashHit`) and its gaps (`prefab_smash_gaps`):
  a vox of its model with a frame's voxels gone, remeshed as a crack vox's, shown in its place once meshed
  (`smash_show_system`). `VoxCracks` keeps the frame each voxel goes on, its health picks the frame.
- Chips: the voxels a frame takes fly off as cubes (`smash_chips_system`), each from
  where its voxel was, its size, turn, colour and light ([particles.md](particles.md)). None on the way back.
- Healed: the frames go back, the last voxels gone the first put back. Whole, the vode shows and its gaps go.
- Broken: its voxel goes to air, by a hit here or a room's. `remove_vodes` tags its vode `SmashBreak` and
  `smash_break_system` makes the pieces (`prefab_smash_piece`): the voxels left, each a vox with a body, from where it
  was. The vode goes once they're drawn (`smash_piece_system`). They shrink away at the end of their life.
- Drops: what its kind's loot group gives (`LootLink`, [items.md](items.md#loot)) by the realm's seed and the block's place, in
  place of the block's item ([pickups drops.c](../../src/pickups/sys/drops.c)).

## A voxel drawn by an entity (VoxelDrawn)

The crack vox replaces its block's look without changing the grid: the chunk keeps the voxel (collisions, light and
saves don't change) and only stops drawing it.

- A chunk's child with `VoxelDrawn` and `VoxelLocalPosition`: both meshers' grids read its voxel as air at full
  detail (`voxel_grid_hide_drawn`, meshing3 [fun/drawn.c](../../src/meshing/meshing3/fun/drawn.c): `chunk_voxel_grid`
  for cpu meshes and smooth lights, `chunk_gpu_grid_fill` for gpu), so its own faces go and its neighbours' faces
  into it show (a crumbled vox has holes). The chunk has `VoxelsDrawn` while it has any (only those are looked
  through). Coarser lods draw the block as always.
- Handed over without a gap each way ([sys/block_crack.c](../../src/vodes/vodes3/sys/block_crack.c)):
  - hit: the chunk leaves the voxel out only once the crack vox is meshed and showing (`block_crack_shown_system`
    adds `VoxelDrawn`)
  - healed: the crack vox stays under the chunk (`Busy` 1, then 2) till the chunk has meshed the block again, then
    goes (`block_crack_handoff_system`); `chunk_meshes_loading` counts a gpu mesh's count still coming back
    (`MeshFence`)
  - while both draw it a frame or two, the crack vox is a hair bigger (`Scale1` 1.004): no z fighting
- The entity in its place is a `BlockStandIn` ([fun/stand_in.c](../../src/vodes/vodes3/fun/stand_in.c)): a vox of its
  block's model, lit as the block, handed back the same way whichever it is, a crack vox or a placed block's
- However `VoxelDrawn` goes (healed, despawned, deleted with its chunk), the chunk meshes it again: an observer on
  its removal (`voxel_drawn_removed`, chunks3), so no path that deletes it has to know.

## A placed block fades in

A solid block a player places (a `VoxelNodeUpdate` of `zox_voxel_origin_player`) is in the voxels at once. A stand in
(`prefab_block_placed`) with `VoxelDrawn` is spawned the same frame, before the chunk is meshed, so the chunk never draws it
first (`block_placed_system`, [sys/block_placed.c](../../src/vodes/vodes3/sys/block_placed.c)). It fades in (`MeshFade`), then
hands its voxel back to the chunk (`block_placed_shown_system`). Broken or replaced before that, it goes too. None with the Fades
setting off, nor for a block vox, which fades in by itself.

## Lighting a crack vox

A crack vox is lit as the terrain lights its block's faces, so it doesn't show by a lamp or at night.

- It draws with `material_colored3D_faces` (its `MaterialLink`, rendering3
  [mat/colored_faces.c](../../src/rendering/rendering3/mat/colored_faces.c)): each face blends its 4 corner lights,
  the sky's and blocks' (`colored3D_faces.frag`); its face from the screen's derivatives, its place on it from the
  block's centre and size.
- Its `FaceLights`: each face's corners from `smooth_face_lights` (the terrain's smooth lights,
  lights3 build_smooth.c), set as it spawns (`block_crack_face_lights`) and again when its chunk's lights change
  (`relight_block_voxes`).
- Vox ambient occlusion only darkens (meshing3 dat/_.c): an open face is its palette's colour, as its block's texture
  bakes it, so a vox of a block matches it.

## One of a kind up close

A block with a `BlockUniqueGraph` (flowers, debris, vines, bones, trees: zoxel/src/blocks/ins) is one of a kind up close, a shared shape
further off ([design](../design/blocks.md#variety), [sys/unique.c](../../src/vodes/vodes3/sys/unique.c)).

- Within `vodes_unique_distance` chunks of the camera a vode gets a model of its own (`UniqueModelLink`, its child), its graph
  run on a seed from its place in the world: the same each time, nothing saved. Two are begun a frame
- It shows the shared model until its own is meshed (`UniqueModelNew`), and again once it's further off, its own deleted
- `BlockUniqueColor`: how much one's colours vary too. None on vines, which join from block to block in one colour
- Block Res changed, they're all made again at it (`vodes_unique_again`), as big as the shared one whatever its depth
- It has one mesh, its finest (`spawn_vox_lods_from`): it's only seen up close. An instance asking for a coarser one than its
  model has gets the next finer (`get_model_lod_mesh`)
- **One of limbs** (a tree) is drawn on a skeleton of them, a depth finer than the shared one, so it sways in the wind
  ([limbs](models.md#limbs)). Its limbs are the shared one's by its seed, each turned a little (`LimbsLike`), its leaves its
  own: the shared one shows till the skeleton's mesh is up, and the change is hardly seen. Tst `tree_vode`
- **Clinging ones join** (`BlockClinging`: vines): what's placed writes, in the voxel's block data, the side it holds and which
  edges it goes on over ([block_joins.c](../../src/chunks/chunks3/fun/block_joins.c): `block_joins`, `set_block_joins`).
  Its own model gets them as `ModelJoins`, so its stems cross an edge where its neighbour's do, along a wall, into an
  inside corner or round an outside one. The shared shapes only join along one flat side
- A chunk that has some is `VodesUnique`, one with some to change `UpdateVodesUnique`: as one spawns, its `RenderDistance`
  changes, or the setting does
- Each is a mesh and a draw of its own. The instance renderer finds a mesh's command by its `InstanceCommand`, not a search,
  and has room for any number. 1684 flowers in view at 1280x720: 67 to 76 fps, 90 all shared (2026-12-26)

## Settings

[src/vodes/set/_.c](../../src/vodes/set/_.c):

| value | what |
|---|---|
| `block_crack_frames` | its cracks' stages, 10: its health picks one, the last black as it breaks |
| `block_crack_frame_rate` | frames a second its cracks grow or heal by |
| `block_health_regen` | its health regen stat's starting value (health a second times `regen_rate`) |
| `block_vox_cracks` | the Vox Cracks setting (video): a crack vox, or textured cracks |
| `vodes_unique_distance` | the Unique Blocks setting (video), a slider: chunks out from the camera's, 0 none, 1 its own |
| `smash_pieces_max` | the most smashed pieces lying about, 72: the oldest go for new ones |
| `smash_piece_life` `smash_piece_shrink` | seconds a piece stays, 9, and of those the last it shrinks over |
| `smash_chips_max` | the most chips a frame of a block's gaps throws |
| `block_chips_hit` `block_chips_break` | chips of an ordinary block a hit throws, and more as it breaks; their life, speed and spread are beside them |
| `block_rumble_hit` `block_rumble_break` | how a player's gamepad shakes |

Per block kind, on its meta: `BlockHealth` (its health's range), `BlockCrumble` (0 to 255, how much of its crack
lines fall away: set in zoxel/src/blocks/ins), `BlockInvinsible`.

## Tests

| test | checks |
|---|---|
| `block_health` | its stats the realm's, its regen linked, it heals and goes, the chunk's grid and mesh while cracked and healed, no frame without the block drawn |
| `block_chips` | a hit throws as many chips as asked, its model's colours and voxels' size, off where it is hit; none off a block without a model |
| `block_placed` | a player's solid block fades in, its voxel there at once, the chunk drawing it only once it's in; broken half way its stand in goes |
| `block_crack_textured` | the same with textured cracks: the chunk drawing the block all along |
| `vox_crack` | walks wrap edges, frames only add, widening covers it by the last, crumble, popping (no world) |
| `vox_gaps` | a smashable's gaps: each frame takes more of its own voxels, the last leaves pieces apart that hold all that's left (no world) |
| `block_smash` | hit, its gaps grow and chips fly, it heals whole, breaks into pieces of the voxels left that fall, rest and go, its coins once |
| `texture_crack` | the textured faces: cracks bleed round edges, every pixel black on the last (no world) |
| `block_break` | breaking blocks across a chunk seam, the faces left |
| `vode_fade_out` | a block vox streamed out fades out let go of its voxel, turns back loaded again mid fade, is deleted once hidden, and goes at once with its chunk |
| `block_joins` (chunks3) | what a clinging block holds and joins: beside it, up a wall, round a corner, over nothing; its data read back |
| `vode_unique` | two side by side each their own shape, the shared one further off, the same as before once back, shared with the setting at 0 |
| `tree_vode` | a tree on its own skeleton up close, the shared one's instance further off; its trunk stops a body, its crown doesn't; a block of its trunk broken, all of it goes for its trunk's wood; gone with its chunk |
| `chest_mask` | the chest's body and lid split its whole exactly at the lid's line, the latch's top on the lid (a lid cut low fails) |
| `chest_lid` | its lid's hinge fixed as it swings, each way at two scales; shut at rest, open its front up and back (a lid off its pose fails) |
| `chest_fill` | a chest's own loot group before its kind's, none with neither; what the group gives in its first slots |

`bash bsh/tool.sh block_shot chest --use`: a chest shut, opening and open with its windows ([tools.md](../engine/tools.md)).

## Things that caught us

- `DestroyInTime` 0 means none: it doesn't delete. `DestroyInFrame` deletes this frame.
- `RealmLink` is a link: `zox_has(e, RealmLink)` is false, read it with `zox_get_link`.
- `prefab_block_vox` has no gpu mesh components: a vox drawn on its own derives from `prefab_vox`.
- A realm block's model has no `BlockScale` (it's sized where it's drawn): a clone keeps its own then
  (`clone_vox_system`), so set it to the block's size over its voxels.
- A crack vox's `ModelFrame` 255 is nothing shown yet: its first frame shows its target at once.

## Planned

- Breaking off parts of a block vox (minivoxes) with the same frames, and parts of other models
- Per block kind regen (its meta, beside `BlockHealth`)
- Particles from a hit block in its voxels' colours (next.md, Blocks)
- Chests: their contents saved with their chunk, npcs' chests
