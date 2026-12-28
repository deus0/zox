# Spawning

When a town needs a beacon, give it `Position3D`, a `Color` and a `CharacterLink` to the subject first.
Add `SpawnBeacon` once to request creation. The tag selects just the towns with pending work. The
[registration](systems.md) uses `zox_system_1` in `zoxp_spawn` because this callback creates instances.

```c
// src/beacons/sys/spawn.c
void beacon_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Color);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Color, glow);
        if (!zox_get_link(world, e, BeaconLink)) {
            const entity beacon = spawn_beacon(world, prefab_beacon, e, position->value, glow->value);
            const entity character = zox_get_link(world, e, CharacterLink);
            zox_set_link(world, beacon, CharacterLink, character);
            zox_link(world, e, BeaconLink, beacon);
        }
        zox_remove(e, SpawnBeacon);
    }
    zox_sys_on_end();
} zoxd_system(beacon_spawn_system);
```

The town's link prevents a repeated request from making a second child. A missing character leaves the beacon
unlit. The producer can link a subject later. A main-thread system still defers commands. Avoid reading
back the child immediately. See [instances](instances.md).

Use an [observer](events.md) for a small one-off reaction. A spawn pass is useful for queued work, especially
when a burst needs a frame budget. Leave unprocessed requests tagged and measure the merge as well as the
callback. See [world labels](../../src/stats/sys/world_labels.c) and [spawn costs](../engine/spawning.md).

## Many at once

Emitters let out particles every frame, up to thousands. One at a time each is a command for its instance and one for every value, replayed at
the merge. A batch (`zox_bulk_spawn`) puts them all straight into their table. Use it for many of one prefab in a frame. For
one or two it saves nothing you can measure in a frame ([numbers](../engine/spawning.md#a-batch-against-one-at-a-time)), so spawn those as above.

Two steps: go through every row and only note what to spawn, then spawn once the iterator is done.

```c
// src/particles/particles3/sys/emit.c, shortened
void particle3d_emit_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    Particle3Emission_array_d* emissions = create_Particle3Emission_array_d(16);
    uint number = 0;
    while (zox_sys_next()) {
        zox_sys_begin();
        zox_sys_in(Position3D);
        zox_sys_in(ParticleEmitRate);
        for (int i = 0; i < it->count; i++, number++) {
            zox_sys_e();
            zox_sys_i(Position3D, position);
            zox_sys_i(ParticleEmitRate, rate);
            Particle3Emission emission = get_particle3_emission(world, e, number);  // what its prefab says
            emission.count = rate->value;
            emission.position = position->value;
            Particle3Emission_array_d_add(emissions, emission);
        }
    }
    spawn_particle3_emissions(world, emissions);    // a zox_bulk_spawn for each prefab
    dispose_Particle3Emission_array_d(emissions);
    zox_sys_on_end();
} zoxd_system(particle3d_emit_system);

// its registration
zox_system_immediate_all(particle3d_emit_system, zoxp_writable,
    [in] transforms3.Position3D, [in] particles.ParticleEmitRate, [none] Particle3DEmitter);
```

The batch itself takes an array of values for each component, a value an entity
([spawn_particle3_batch](../../src/particles/particles3/fun/spawn.c), the [batch_spawning sample](../../sam/basics/batch_spawning/_.c)):

```c
const entity ids[] = { zox_isa_id(prefab), zox_id(Position3D), zox_id(Color) };
void* data[] = { NULL, positions, colors };     // in the order of ids, NULL for a prefab or a tag
const entity* spawned = zox_bulk_spawn(world, count, ids, data, 3);
```

- **`zox_system_immediate_all`, not `zox_system_immediate`.** That one is called for each table, and things with a parent each (`ChildOf`) are
  in a table each: a hundred emitters on a hundred characters would be a hundred batches of one (tst `flecs_system_all`)
- **In `zoxp_writable`**, the frame's end, where it adds no merge. In `zoxp_spawn` it splits the main thread's run ([why](../engine/thread_safety.md#keeping-merges-few))
- **`zox_sys_world2()`**, the world. A batch asserts on a stage, so not from a normal system (tst `flecs_bulk_deferred`)
- **A batch a prefab.** All of one go into one table
- **What is noted is local to the call**, made and freed in it, as long as it has to be: no buffer kept, no cap
- **What only the prefab knows needs no array.** Its instances have its values, and an `OnSet` observer hears them too, as a particle's life starts its fade
- **An `OnAdd` observer runs before the data is in**, an `OnSet` one after (tst `flecs_bulk_observers`)
- **Parents after** (`zox_bulk_parent`), a call for each child, so a batch of children wins less ([measured](../flecs/speed.md#ways-of-spawning-and-deleting))
- **`spawned` is flecs' own**, copy it before the next batch
