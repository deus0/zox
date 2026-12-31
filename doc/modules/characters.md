# Characters

Characters hold gameplay state only. Voxels, meshes, renderers and skeletons are **child entities** spawned from lower modules. Characters *use* them, they don't *extend* them.

---

## Entity Structure

```text
character (characters)          gameplay, transform, LOD state, VoxLink, RendererLink, SkeletonLink
 │
 ├─ renderer_child (rendering)   model characters: instances a lod mesh (InstanceLink)
 │
 ├─ vox_lods (models)            CharacterUnique: a cloned copy of its model (VoxLink)
 │   └─ vox_mesh per depth       its own lod meshes, instanced by renderer_child
 │
 ├─ vox_combined (models)        skeleton characters: body parts combine into this (VoxLink)
 │
 ├─ skeleton (bones)             SkeletonLink: Skeleton, BoneLinks, animation state
 │   ├─ bone (root)              chest bone, child bones nested below it
 │   │   └─ ... head bone        the first person camera is parented here
 │   └─ skeleton_mesh per depth  ActiveMesh / PreparingMesh links on the skeleton
 │
 └─ body slots (parts)           only on skeleton characters, from prefab_character3_skeleton
```

### Character Kinds

| Kind | Marker | Children |
|---|---|---|
| Instanced | has `ModelLink` | `renderer_child` instancing the model's `ModelLods` |
| Unique | `CharacterUnique` tag (+ `ModelLink`) | cloned `vox_lods` + `renderer_child` instancing the clone's lods |
| Skeleton | `SkeletonOwner` tag | `vox_combined` + `skeleton` (bones and skeleton meshes), linked with `SkeletonLink` |

- There is one base prefab, `prefab_character3`. Skeleton characters use `prefab_character3_skeleton`, a child of it that only adds the `SkeletonOwner` tag.
- Gameplay variants derive from these: `prefab_character3_npc`, `prefab_character3_skeleton_npc`, `prefab_character3_player`.
- A player's (`characters3/pre/player.c`) has only what characters knows. Each module above adds its own part as it's
  imported: the inventory (items), actionbar (actions), skillbook (skills), crafting's slots, what picks up (pickups), the
  body (parts), its use and leave (controllers). A module with a new part does the same (tst player_parts).
  A prefab doesn't get a child its own prefab gets later, so parts adds the body to both
- Unique vs instanced is data, not a prefab. Gam adds `CharacterUnique` to realm metas when `is_characters_instanced` is 0.

### Ghosts

- The realm's ghost kind is a skeleton meta (npcs/fun/ghost.c `spawn_character3_meta_ghost`, made by gam's characters.c with
  theme colours `theme_pick_ghost`): `Ghost` (parts skip its legs), `DisableGravity`, a see-through material
  (`MaterialLink`, `spawn_vox_material_see_through`, its alpha) and a `ParticleStreamer` from the hips.
- `setup_character3` copies the kind's `MaterialLink` and its streamer to each one. A see-through owner's skeleton draws in
  `skeleton3_transparent_render_system` (bonet, blended, no depth writes).
- `ghost_hover_system` floats it `ghost_hover` (0.25m) over the ground under it (npcs/sys/ghost.c, tst ghost_body).
- XR uses it as the player's ghost body while theirs lies (xr/fun/body.c `xr_ghost_body`); a ghost
  monster is the same kind with `Monster` added.

### Jumping

One way for every character, 3D or 2D ([jump](../../src/characters/jump/_.c)). It needs `Grounded` and a gravity, no component of its own.

- **Ask**: `zox_add(character, TriggerJump)`, by a player, an npc, a touch button or a script. `jump_event` answers it and takes it off, whether
  it jumps or not. `get_character_can_jump` says if it would.
- **Its clock** is `Jump`, there from its first jump: seconds left of its crouch and push, 0 in the air, below 0 since it landed. The
  forces run it down (`jump_force_system`, `jump2_force_system`), then `jump_land_system`.
- **Events**: `Jumped` and `Landed`. The sounds and the gamepad's rumble are their observers. Another module adds its own.
- **Its arc** is a game's to set ([set](../../src/characters/jump/set/_.c)): its weight going up, once its key's let go (`JumpLetGo`: a tap is
  a hop) and falling (`jump_weight_system`), and `zox_jump_late`, seconds after walking off an edge that it may still jump (`AirTime`).
- **After a landing** a 2D character waits `zox_jump_land_time2` seconds before its next jump, a 3D one jumps at once.
- In water an ask is a stroke up ([swimming](../features/water.md#swimming)).

Tests: `jump_asked`, `jump_landed`, `jump_strokes` (bare characters at 240, 60 and 10 frames a second), `jump_no_time` (a frame of no time), `jump_uneven`, `jump_press`, `jump_tap`.

### Floating

`float_begin(world, kind, metres)` makes a kind of character float ([floats](../../src/characters/floats/_.c)), a jelly at 1.1 over its ground.

- **Its force** (`float_system`): held up against its gravity, pushed as its bell closes and drawn down by the same over the whole beat (`FloatPulse`), so
  it rises and sinks about its height. A weak spring brings it back to `FloatHeight` and a slow push that turns by its seed keeps it drifting.
  Only forces, so a hit moves it and it comes back. Dead, asleep or held still it has none
- **Its ground** is what's under it by a probe (`SurfaceProbe`), blocks, smooth ground or a crate, up to `float_reach` under its height. Over none it sinks
- **It swims**: the move pushes it as its bell closes (`float_stroke`), so it's slow to speed up and to stop
- **Its bell** (`BellBone`) gets narrower and taller with the beat (`float_squeeze_system`), what hangs from it is taken along ([tentacles](bones.md#tentacles))
- `Flying` (physics3) isn't used for it: a byte that's on or off has no height to hold

Tests: `float_height`.

---

## Where Things Live

| Module | Provides |
|---|---|
| rendering | `renderer_child` prefab, `spawn_renderer_child()`, `RendererLink`, skeleton render system |
| chunks3 | `VoxLink`, `build_vox_mesh_at_depth()`, `combine_vox_system`, `clone_vox_system` |
| models | `vox_data`, `vox_lods`, `vox_mesh`, `vox_combined` prefabs, `vox_children.c` helpers, `renderer_lod_system`, `get_model_bounds()` |
| bones | `skeleton` + `skeleton_mesh` prefabs, `spawn_skeleton()`, `get_skeleton()`, skeleton mesh systems, bone weights, `grow_bounds3()`, `vox_link_bounds3_grow_system` (bounds from a `VoxLink` child) |
| characters | `character3` prefabs, `character_children_spawn_system` (decides which children to spawn) |
| parts | body slots, `body_combine_system` (into the vox child), `character_bone_spawn_system` (into the skeleton) |

Module order matters: `chunks → physics → models → bones → characters → parts`. A lower module must never reference a higher one. If characters needs something render related, add a helper to a lower module and call it.

---

## Lifecycle

1. `spawn_character3()` instances a prefab, sets transform, `ModelLink`, `RenderDepth`, `MaxRenderDepth`, and bounds from the model.
2. `GenerateCharacter` goes active → `character_children_spawn_system` (`zoxp_spawn`) spawns the children:
   - `SkeletonOwner` → `spawn_vox_combined_child()` + `spawn_skeleton()`
   - `CharacterUnique` → `spawn_vox_cloned_child()` + `spawn_renderer_child()`
   - otherwise with a model → `spawn_renderer_child()`
3. Skeleton characters:
   - `character_body_spawn_system` spawns body slots and parts.
   - `body_combine_system` fills the vox child's `CombineList`, sets `MaxRenderDepth`, and sets `RenderDepth` from chunk distance.
   - `combine_vox_system` builds the voxels → `VoxelNodeDirty` → `ChunkUpdate` on the vox.
   - `character_bone_spawn_system` spawns bones under the skeleton → `SkeletonDirty`.
   - `skeleton_meshes_system` sees the vox `ChunkUpdate`, spawns or rebuilds a mesh for the depth, and swaps it in when built.
4. LOD: chunk systems set `RenderDepth` on the character, the set is the event.
   - `renderer_depth_event` adds `UpdateRendererLod`, its `renderer_lod_system` sets the renderer's `InstanceLink`.
   - `skeleton_meshes_system` prepares or reuses a mesh when its own (preparing, or active) is of another depth.

---

## The move

`character3_move_system` ([sys/move.c](../../src/characters/characters3/sys/move.c)) walks and turns every character the same. Whoever
runs one says what it wants, nothing else pushes it: a player's input ([movement.c](../../src/controllers/controllers3/sys/movement.c)) or
an npc's ai ([npcs.md](npcs.md#how-they-move)).

| Component | Says |
|---|---|
| `MoveDirection` | where it wants to go, world, flat. In its own frame each axis is -1 to 1, a shorter one walks slower |
| `FaceDirection` | the way it wants to face, zero for no turn |
| `Running` | tag, it runs |
| `CharacterSpeed` | its speed stat, 1 a player's start, kept by `character_speed_system` (stats). The move scales its top speed and push by it, curved (`speed_stat_curve`) |

- turning closes at most a third of the gap in a frame, so it never swings past, at 10 frames a second either
- top speeds, power and turning are in [set/move.c](../../src/characters/characters3/set/move.c), a game sets its own
- **steered** (`move_quick` over 0): one top speed any way it goes, quick to it and quicker to a stop (`move_brake`), the push for it
  worked out with its drag, so the same at any frame rate (tst `move_steer`). `move_climb` slows it up steep ground. 0, zoxel's, pushes
  along each axis by `move_power`
- it runs after the input, so a key moves its character the same frame: `zox_system_character3_move`, called by the last module
  to say how a character moves (controllers3)

---

## A player's character

[player_characters](../../src/characters/player_characters) has it over a game.

### Where a new game starts
1. The player's state is new: once its realm's textures are made (and in local coop, the first player has its place),
   `player_start_system` adds `SpawnPlaceAsked`.
2. Towns answers (`town_start_system`, src/towns/sys/start.c): once the regions are made it sets the player's `SpawnPosition`,
   and its `HomePosition` for respawns, and takes the ask off. It's by the bed of a home, one each, in the realm's pick of
   town (the terrain's `TownLink`). If the first player loaded its game it's the town closest to them.
3. Its camera goes there, its land streams in and it's starting. `SpawnPosition` is used up.

Joining a room gives a `SpawnPosition` (its host's), so nothing is asked. A game with its own start sets one, or answers the
ask itself. Tests: `player_start`, `town_start`, `coop_homes`.

A player with no screen (a text game, a run without a window) has no camera: `player_add_streamer` makes the player its own
streamer. It's at its place while its land loads, then `player_streamer_system` keeps it at its character, and stays when
that one dies. Whatever moves the land asks `player_streamer`, the camera when there is one. `on_boot_game_ui` adds it when
there's no window. Test: `player_streamer`.

### Its spawn, respawn and end
- `player_begin_system` spawns it once its land's there: at its bed, its place, or as its [journal](saves.md#playerjournal)
  had it. `player_spawn_gate`
- `player3_respawn_system` sees it dead. At the respawn its body saves and goes, and its camera moves to its bed for the next.
- The game over, it saves and goes (`eve/end.c`). `end_game_cleanup`

What others keep for it they do themselves, by its tags: [logs](logs.md) gives it a log and keeps that over a respawn, huds shows what
its journal has to say (`CharacterNotice`). Tests: `game_log_owner`, `character_notice`.

---

## Skeleton Meshes

- A mesh per render depth is spawned **only when needed**, then cached, like terrain chunk meshes.
- `PreparingMesh` builds while `ActiveMesh` renders. They swap when the prepared mesh is ready: `MeshBuilt` and no `BuildMesh` / `BuildMeshWeights` / `SkeletonMeshDirty` / `MeshDirty`.
- When voxels change, cached meshes are deleted and the active mesh rebuilds in place.
- Build pipeline: `BuildMesh` → `skeleton_mesh_build_system` → `BuildMeshWeights` → `bone_index_generate_system2` (each face its voxel's bone from the vox's `BoneNode`, blended at joints, [skeletons.md](../features/skeletons.md)) → `SkeletonMeshDirty` → bone upload (adds `MeshBuilt`) → `MeshDirty` → mesh upload.
- `SkeletonUpdate` (bones respawned) re-triggers weights on all of a skeleton's meshes.

---

## Tips

- **Never spawn children in `spawn_character3()`.** Realm meta characters are created with it and then made prefabs. Children would be left as orphans under a prefab. Spawn from a system, since systems skip prefabs.
- **Spawning entities must be `zox_system_1` in `zoxp_spawn`.** Flecs aborts in `flecs_new_id` when creating entities from multithreaded systems.
- **Deferred links:** values set with `zox_setv` / `zox_link` aren't readable until the next merge. Pass results along directly, e.g. `spawn_vox_cloned_child()` returns the lods for the renderer.
- **Render children get their transform from the hierarchy.** Give them `Position3D`, `Rotation3D` and `LocalPosition3D` / `LocalRotation3D` at zero. Entities without `Position3D` (vox children) stop the recursion, so don't put renderable things under them.
- **`RenderDisabled`:** use `set_entity_render_disabled()` (streaming) so children follow. Spawned children should copy their owner's value at spawn.
- **Reaching the skeleton:** use `get_skeleton(world, character)` for anything on the skeleton: hand/head/shoulder bones, `RaiseShoulder`, `SwingStart`, `WalkState`, `SkeletonDirty`.
- **Mesh build settings live on the vox**, not the character: mesh building reads its vox child (`VoxLink`).
- **Waiting on children:** systems that need a child (`body_combine_system`, `character_bone_spawn_system`) skip the entity until the link is valid, rather than consuming their dirty state.
- **Writing to a child from a multithreaded system** with `zox_setm` is fine when each child belongs to one owner. Structural changes still go through deferred commands.
- **Vox data `RenderDepth` is always max depth** (raycasts read it). The owner's `RenderDepth` picks which mesh to show.
- **Links are flecs pairs** (`zox_link`, `zox_set_link`, `zox_get_link`), declared non-fragmenting so they don't split tables. See [links.md](../engine/links.md):
  - `zoxd_nf_link`: one target, linking again replaces it (Exclusive).
  - `zoxd_nf_links`: many targets, iterate with `zox_each_link`, count with `zox_get_links_count`. Not kept in insertion order.
  - `zoxd_nf_link_owned`: the linking entity is deleted with its target (`UIHolderLink`: 3D UIs die with their character).
  - Links can't be used in system queries. Use a tag to select entities (i.e. `SkeletonOwner`, `DataUI`) and `zox_get_link` inside.
  - A link to a deleted entity is removed by flecs automatically. Use `zox_on_unlink` to react, see `on_unlink_ChunkLink`, `on_unlink_DataLink`.
- **Owned lists are children** ([children.md](../engine/hierarchy.md)): model variants are children of their `ModelGroup` (`get_model_variant()`), and notes are ordered children of their music.
- **Untested paths:** `CharacterUnique` (only used when `is_characters_instanced` is 0).
