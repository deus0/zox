# Spawning

How entities are made, what it costs, and how to keep it cheap. Learned finding lag spikes crossing chunks
(2026-11-12).

## The formula

```c
const entity e = zox_ins(world, prefab);       // an instance of a prefab
zox_set(e, Position3D, { position });          // its values
zox_set_parent_non_fragment(world, e, parent); // its parent (see below)
```

- Spawn from a prefab, set what differs. Prefabs hold everything shared.
- A realm's spawns are prefabs (mostly: some spawn their vox data, biomes aren't), i.e. a character kind is a
  prefab of a base prefab, instances copy its children (stats, body slot) when spawned.
- Spawn in `zoxp_spawn`, from `zox_system_1` systems (deferred, main thread), see [systems.md](systems.md).

## What it costs

Most of a spawn's cost comes after the system, when flecs merges the frame's changes:

- **Tables.** Every new combination of components is a new table, and every new table is checked by every
  observer and query. `ChildOf` gives every parent's children their own tables, so many parents spawning
  children made hundreds of tables a frame. Use non fragmenting parents (`zox_set_parent_non_fragment`), see
  [children.md](hierarchy.md).
- **Moves.** Each component or tag added or removed moves an entity between tables, each move notifies
  observers. A spawn that sets ten components moves ten times, state tags (`Dirty`, `PreInitialize`) move twice.
- **Names.** Naming an entity indexes it, names are for debugging, `ZoxName` is for labels in game.
- **Children.** An npc brings its stats, slots, body, skeleton and bones, a label with a glyph per letter: one
  npc is dozens of entities.

## Keeping it cheap

- **Prefabs carry structure, systems set values.** Give prefabs their children once (realm generation gives
  character prefabs their stats, `fill_character_base_stats`), roll per instance values after (a set doesn't
  move an entity).
- **One kind of children through a prefab's tree**, non fragmenting (children.md).
- **Spread spawning over frames.** Several spawners landing in one frame (a chunk's block voxes, npcs, their
  labels' glyphs) are the worst frames, each can do its share a frame and leave the rest.
- **Batches** (`zox_bulk_spawn`): many entities straight into their table with their data, for many of one prefab at once. Particles are
  spawned so. How, and what to look out for: [the pattern](../patterns/spawning.md#many-at-once). What it saves is
  [below](#a-batch-against-one-at-a-time)
- **Fewer entities.** A label as one mesh, not a glyph entity per letter: name labels and markers use glyph maps
  (`TextGlyphMap`, [uis.md](../modules/uis.md#glyph-maps)), 3 entities a label, not 17; other texts keep their glyphs.

## A batch against one at a time

What a frame of emitting costs, ms, one at a time in a deferred system then in a batch (2026-12-29, release, 16 threads, no drawing, `perf_particle_emit`).
Each the median of 5 runs, the two ways in turns. A particle lives 5 frames, so merges have as many deletes as spawns.

| Particles a frame | System | Merges | Frame |
|---|---|---|---|
| 1 | 0.000, 0.002 | 0.003, 0.001 | 0.21, 0.20 |
| 10 | 0.001, 0.003 | 0.013, 0.004 | 0.18, 0.17 |
| 100 | 0.008, 0.008 | 0.12, 0.03 | 0.31, 0.21 |
| 1000 | 0.07, 0.04 | 1.11, 0.31 | 1.41, 0.55 |
| 10000 | 0.74, 0.33 | 10.6, 2.9 | 12.0, 3.6 |

- From one emitter. From a hundred, each in a table of its own, it's the same within 0.03 ms: they share the batch
- At 1 and 10 a frame the difference is a hundredth of a ms, less than a frame moves by itself. From 100 on it's in the frame
- 2000 entities with 3 children each win less, their parents are set one by one (`tst mass_spawn`)

## Measuring

- `--profile` logs slow frames' spawned prefabs ("spawned most"), commands and tables made.
- `bash bsh/tst.sh perf_stream`, `tables_stream`, `mass_spawn`, `npc_stats`, `npc_skeletons`.
