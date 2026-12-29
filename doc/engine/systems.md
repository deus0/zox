# Systems and Phases

How a frame runs: systems in phases, in order. See [architecture.md](architecture.md) for systems vs events.

## A frame

Zoxel runs its own pipeline of phases ([src/_/flecs/dat/pipelines.c](../../src/_/flecs/dat/pipelines.c)), each after
the one before:

| Phase | What runs there |
|---|---|
| `zoxp_dbg_begin` | debug, start of the frame (the profiler's, wrapped round the rest: src/_/profile/dat/phases.c) |
| `zoxp_begin` | the frame begun: sdl events, the xr frame |
| `zoxp_spawn` | spawning: characters, ui, chunks' npcs, stats (`zoxp_inputs_extract` too), includes threaded work |
| `zoxp_gpu_upload` | meshes and textures to the gpu, main thread |
| `zoxp_octree_write` | voxel octrees written (blocks placed, terrain generated) |
| `zoxp_octree_read` | octrees read (chunk sides, lights), no barrier, see [thread_safety.md](thread_safety.md) |
| `zoxp_update` | state and update (`zoxp_state`, `zoxp_initialize`, `zoxp_files`, inputs) |
| `zoxp_post_update` | the end of the update, in its run: saves written (`zoxp_save`), who may touch whom looked for |
| `zoxp_contacts` | after a barrier: what bodies do to each other, every push of the frame in |
| `zoxp_physics` | after a barrier: movement (`zoxp_load`), see [physics.md](../modules/physics.md) |
| `zoxp_follow` | what follows moved bodies: trails, ik targets, orbit cameras, after a barrier |
| `zoxp_locals` | after a barrier: local transforms placed, ui layouts, ik solves |
| `zoxp_bodies` | bones as bodies on their joints, after every pose, by the worker that posed them (bones/muscles/sys/bodies.c) |
| `zoxp_hierarchy` | main thread: local to world transforms, parents first (see [Trees by depth](#trees-by-depth)) |
| `zoxp_views` | main thread, the same run: what goes by the cameras once they're placed: portals' views, rays at canvases |
| `zoxp_matrices` | everything placed: world transforms to matrices, what reads places (sounds, rays) |
| `zoxp_cameras` | view and projection matrices, chunks culled |
| `zoxp_render` | drawing, main thread |
| `zoxp_end` | time, presenting the frame (`zoxp_time`, `zoxp_render_end`), main thread: one run with `zoxp_render` |
| `zoxp_cleanup` | removing states, destroying (`zoxp_reset`, `zoxp_remove`, `zoxp_destroy`, `zoxp_inputs_reset`) |
| `zoxp_writable` | the frame's writable world steps, immediate: batches spawned (particles), saves' identify, the player's journal and the pals' when asked for |
| `zoxp_dbg_end` | debug, end of the frame |

The aliases (`zoxp_state` is `zoxp_update` and so on) are names for what a system does, use them.

- [Core cleanup](../../src/_/sys/_.c) converts `PreInitialize` to `Initialize` and `Refresh` to `Update`.
  `Initialize` and `Update` are removed on a later cleanup pass. Another `Refresh` preserves `Update`.
- `Dirty` has its own removal observer. See [events](../patterns/events.md) for repeatable transitions
  and [phase selection](../patterns/systems.md) for the difference between order and synchronization.

## Audit (2026-12-26)

Active systems by phase in a game (`tst pipeline_syncs`), and the merges each ends with. 10 merges, one more with a headset.
An immediate system's own step ends with none ([when it costs one](thread_safety.md#keeping-merges-few)).

| Phase | Systems | Main thread | Merges | For |
|---|---|---|---|---|
| `zoxp_dbg_begin`, `zoxp_begin` | 6 | all | | test frame, sdl events, xr frame begin |
| `zoxp_spawn` | 124 | all | | spawning, inputs, realm data, sounds |
| `zoxp_gpu_upload` | 16 | all | 1 | meshes, textures to the gpu: ends the frame's first main thread run |
| `zoxp_octree_write`, `zoxp_octree_read` | 14 | | | terrain, lights (octrees locked, no barrier) |
| `zoxp_update`, `zoxp_post_update` | 174 | | | state, update, ui, inputs to movement, saves' journals |
| `zoxp_contacts` | 1 | | | loose bodies solved, one worker |
| `zoxp_physics` | 12 | | | gravity, movement, collisions |
| 4 barriers (`*_sync`) | 8 | | 4 | two round the contacts, two in the transform chain ([thread_safety.md](thread_safety.md)) |
| `zoxp_follow` .. `zoxp_bodies` | 18 | | 1 | ik, layouts, bodies |
| `zoxp_hierarchy`, `zoxp_views` | 7 | all | 1 | everything placed, one main thread run |
| `zoxp_matrices` | 11 | | | matrices, sounds, rays |
| `zoxp_cameras` | 7 | 5 | 1 | view matrices, culling; its main thread systems start the render run |
| `zoxp_render`, `zoxp_end` | 15 | all | 1 | drawing, time, present |
| `zoxp_cleanup` | 39 | | 1 | resets, destroys |
| `zoxp_writable` | 2 | `[!]` | | particles in batches; saves' identify, the player's journal and the pals' are off till asked for |
| `zoxp_dbg_end` | 1 | `[!]` | | tests |

- Placing is one main thread run (2026-12-27): it needs no waits between its steps, where the threaded walk had three.
- Main thread systems are all in runs together, none between multi threaded ones (`lint_systems` clean).
- Main thread systems that neither create nor draw (2026-12-29): 25 left of 48, each with its reason beside it and in [refactors.md](../todo/refactors.md#systems-idle-on-the-main-thread)
- What a merge is for, asked of each (17 to 12): culling works out its frustums itself, so it's threaded beside the cameras; an
  immediate system with nothing asked of it is off (a tag's observer turns it on, the same frame); a skeleton's worker
  poses its limbs and turns its bones. The two round the contacts were there by accident and are needed, so they're barriers now.
- The pals' journals are off till one is asked for or a slot takes or lets go of a pal (tst `pals_journal_frame`).
- `zoxp_end` before `zoxp_cleanup`: render and end are one main thread run.

## Kinds of systems

Registered in a module's `sys/_.c` with a query (see [coding_standards.md](coding_standards.md#system-files)):

| Macro | Runs | Use for |
|---|---|---|
| `zox_system` | on worker threads, deferred | most work |
| `zox_system_1` | on the main thread, deferred | creation, GPU calls and other main-thread requirements. A deferred delete alone can run on a worker |
| `zox_system_immediate` | main thread, not deferred | what needs its changes there at once, in `zoxp_writable` |
| `zox_system_immediate_all` | the same, called once for all its tables | [batch spawning](../patterns/spawning.md#many-at-once) |

**On the workers unless it creates or draws.** The main thread is for a system that creates entities, or talks to the gpu, the window or the
speakers. `bash bsh/tst.sh lint_style` fails on a new one that does neither, in itself or in what it calls. Those from before are counted
(`bash bsh/lint/style.sh --list mainthread src/<module>`).

- One that does both is two systems: what moves or counts on the workers, what it creates on the main thread. The lint doesn't see
  these, the creating half hides the other.
- Reading a parent is no reason for the main thread: flecs searches up a tree on every worker at once (tst `flecs_up_threads`)
- It goes in `zoxp_update`. What it reads of another entity may be a frame old, and that's fine (2026-12-29)
- A text or an array of another entity is read when its tag says it changed (`Update`), not at any time: as it's written it can be half written, the frame
  after it's whole (tst `flecs_tag_reads`)
- A later phase only where two systems write the same value of an entity not their own row, as a push and what adds to it: a write lost
  isn't late, it's gone ([thread safety](thread_safety.md), tst `flecs_shared_adds`: one add in seven lost)

- **Deferred** systems queue structural changes for the next merge. Field writes through output pointers
  happen in place. Adjacent phases may share one worker group.
- **Immediate** systems force synchronization and use `zox_sys_world2()` for the writable world.
  Use them when the operation requires immediate results, as in [identity assignment](../../src/saves/sys/identify.c).
  Changing a spawn system to immediate once changed pause menu ordering.
- [Profiling](../howto/profiling.md) measures system spans across workers. Check actual merges with
  `bash bsh/tst.sh pipeline_syncs`. See [thread safety](thread_safety.md).

## Trees by depth

A tree is placed by a query, not by walking it. `cascade` gives what's nearest its root first, and a parent's place is a term:

```c
zox_system_1(root_place3_system, zoxp_hierarchy,
    [in] ?transforms3.LocalPosition3D,
    [in] transforms3.Position3D(cascade ChildOf),   // the parent's
    [out] transforms3.Position3D, ...
```

- On one thread (`zox_system_1`). Workers each take a share of every depth and don't wait for the one before, so a child could be placed
  before its parent. That's for a tree placed by depth alone; reading what a parent has settled (`up`) is fine on the workers.
- `up` finds the nearest that has the component, past a parent without it. `zox_sys_in_up(T)` gives it and whose it is.
- No `up` term for what's rarely there, optional or not (`!Tag(up)`): it searches to every root to find none. Two of them took
  0.57 ms a frame in a town, the rest of the query 0.17 for its 1000 things. Ask the parent the query gives instead.
- A system's own time leaves such searches out, they're between its calls: time it from outside (`zox_run`) or by the frame.

## Doing less a frame

- `zox_sys_budget(name, ms)`: a time budget per worker a frame, the rest waits for the next frame, at least one
  item always runs (`chunk_sides_system`). Better than counting processed items.
- A spawner's cost is mostly after it (the merge, the observers), so a time budget there doesn't measure it,
  see [spawning.md](spawning.md).

## Finding slow frames

- `--profile`: every frame over 25ms is logged with its systems, merges, observers, commands, tables made, the
  components moved most and the prefabs spawned most.
- `bash bsh/tst.sh perf_stream`: crossing chunks, the slowest frames and systems, `tables_stream`: the tables made.
