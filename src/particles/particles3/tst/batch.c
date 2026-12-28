// tst: particle_batch, the emit system makes every emitter's particles in one call
//  - 40 emitters, each a child of its own parent (a table each), a spot of its own and a rate of its own, one 0 and one below
//  - every other one lets out cubes: two prefabs in one system, each particle one of its emitter's, by its emitter's values
//  - an emitter deleted before it runs lets out nothing
//  - a batch told no life has its prefab's, and its fade starts then too: an OnSet observer hears what a prefab gives
// tst: particle_batch_ends, a batch's particles die on time, their emitter gone meanwhile
//  - fixed frames of 0.1 seconds: a life of 0.45 is over in the fifth frame, all of them there till then
// tst: particle_seeds, a seed is the same particles again, and no two emitters of a frame, or two frames of an emitter, share one
#define zox_tst_batch_emitters 40

static int zox_tst_batch_rate(int i) {
    return i == 6 ? -3 : i % 5;     // 0, 5, 10.. none
}

static void zox_tst_particle_batch_check(ecs* world) {
    entity parents[zox_tst_batch_emitters];
    int expected = 0;
    for (int i = 0; i < zox_tst_batch_emitters; i++) {
        const float3 at = { 1000 + i * 10, 50, 0 };
        parents[i] = zox_new();
        zox_setv(parents[i], Position3D, at);
        const entity emitter = spawn_particle3D_emitter(world, parents[i], zox_tst_batch_rate(i), float3_single(2),
            (color) { 100 + i, 50, 20, 255 });
        zox_setv(emitter, Position3D, at);
        zox_setv(emitter, Brightness, i + 1);
        if (i % 2) {
            zox_link(world, emitter, ParticlePrefabLink, prefab_particle3_cube);
        }
        expected += int_max(0, zox_tst_batch_rate(i));
    }
    const int last = zox_tst_batch_emitters - 1;
    zox_delete(parents[last]);      // its emitter with it
    expected -= zox_tst_batch_rate(last);
    const int before = zox_count_types(Particle3D);
    zox_run(world, zox_id(particle3d_emit_system));
    zox_tst_check(zox_count_types(Particle3D) - before == expected, "[%i] particles made, not [%i]", zox_count_types(Particle3D) - before, expected);
    int made[zox_tst_batch_emitters] = { 0 };
    int wrong_prefab = 0, wrong_value = 0, outside = 0;
    zox_each_begin(Particle3D);
        const float3 at = zox_getv(e, Position3D);
        const int i = (int) floorf((at.x - 995) / 10);
        if (i < 0 || i >= zox_tst_batch_emitters) {
            continue;
        }
        made[i]++;
        const entity prefab = i % 2 ? prefab_particle3_cube : prefab_particle3D;
        const float3 pull = zox_getv(e, Acceleration3D);
        outside += fabsf(at.x - (1000 + i * 10)) > 1 || fabsf(at.y - 50) > 1 || fabsf(at.z) > 1;
        outside += fabsf(pull.x) > 0.4f || fabsf(pull.y) > 0.8f || fabsf(pull.z) > 0.4f;
        wrong_prefab += zox_get_link(world, e, MeshLink) != zox_get_link(world, prefab, MeshLink);
        wrong_value += zox_getv(e, Brightness) != i + 1 || abs(zox_getv(e, Color).r - (100 + i)) > 1;
        wrong_value += zox_getv(e, DestroyInTime) != zox_getv(prefab, DestroyInTime) || zox_getv(e, Scale1) != zox_getv(prefab, Scale1);
        wrong_value += !float3_equals(zox_getv(e, Gravity3D), zox_getv(prefab, Gravity3D));
        wrong_value += zox_getv(e, FadeOutTime) != zox_getv(e, DestroyInTime) || zox_getv(e, AnimationStart) != zox_current_time;
    zox_each_end();
    int wrong_count = 0;
    for (int i = 0; i < last; i++) {
        wrong_count += made[i] != int_max(0, zox_tst_batch_rate(i));
        zox_delete(parents[i]);
    }
    zox_tst_check(!wrong_count, "[%i] emitters let out another count than their rate", wrong_count);
    zox_tst_check(!made[last], "a deleted emitter let out [%i]", made[last]);
    zox_tst_check(!wrong_prefab, "[%i] particles aren't their emitter's prefab's", wrong_prefab);
    zox_tst_check(!outside, "[%i] places or accelerations out of their range", outside);
    const entity ids[] = { zox_isa_id(prefab_particle3D), zox_id(Velocity3D) };
    Velocity3D velocities[2] = { 0 };
    void* data[] = { NULL, velocities };
    const entity bare = zox_bulk_spawn(world, 2, ids, data, 2)[1];
    zox_tst_check(zox_getv(bare, FadeOutTime) == zox_getv(prefab_particle3D, DestroyInTime) && zox_getv(bare, AnimationStart) == zox_current_time,
        "a batch told no life fades for [%f] seconds from [%f], now is [%f]", zox_getv(bare, FadeOutTime), zox_getv(bare, AnimationStart), zox_current_time);
    zox_tst_check(!wrong_value, "[%i] values aren't their emitter's or prefab's", wrong_value);
}

static int zox_tst_batch_alive[8];

static byte zox_tst_particle_batch_ends_ready(ecs* world) {
    static entity emitter;
    static int frame, prefabs;
    if (!zox_tst_particle_prefabs_ready(world)) {
        return 0;
    }
    if (!emitter) {
        zox_tst_step(0.1);
        const entity prefab = spawn_prefab_particle3(world);
        zox_setv(prefab, DestroyInTime, 0.45f);
        prefabs = zox_count_types(Particle3D);
        emitter = spawn_particle3D_emitter_at(world, (float3) { 500, 500, 500 }, 25, float3_one, color_white);
        zox_link(world, emitter, ParticlePrefabLink, prefab);
        zox_run(world, zox_id(particle3d_emit_system));
        zox_delete(emitter);
    }
    zox_tst_batch_alive[frame++] = zox_count_types(Particle3D) - prefabs;
    return frame == 8;
}

static void zox_tst_particle_batch_ends_check(ecs* world) {
    (void) world;
    for (int i = 0; i < 8; i++) {
        zox_tst_check(zox_tst_batch_alive[i] == (i < 5 ? 25 : 0), "after [%i] frames [%i] were alive", i, zox_tst_batch_alive[i]);
    }
}

#define zox_tst_seeds_each 8
typedef struct {
    float3 offset, velocity;
    color color;
    double life;
} ZoxTstSeeded;

// what an emission with that seed makes, from where it's at. Bare: only the spawn, no emitter
static void zox_tst_seeds_make(ecs* world, uint seed, ZoxTstSeeded* out) {
    Particle3Emission_array_d* emissions = create_Particle3Emission_array_d(1);
    Particle3Emission_array_d_add(emissions, (Particle3Emission) { .prefab = prefab_particle3D, .count = zox_tst_seeds_each, .seed = seed,
        .bounds = float3_one, .spread = float3_one, .color = color_white, .fade = 0.2f, .brightness = 1, .size = 1, .life = { 1, 2 } });
    spawn_particle3_emissions(world, emissions);
    dispose_Particle3Emission_array_d(emissions);
    int i = 0;
    zox_each_begin(Particle3D);
        if (i < zox_tst_seeds_each) {
            out[i] = (ZoxTstSeeded) { zox_getv(e, Position3D), zox_getv(e, Velocity3D), zox_getv(e, Color), zox_getv(e, DestroyInTime) };
        }
        i++;
        zox_delete(e);
    zox_each_end();
    zox_tst_check(i == zox_tst_seeds_each, "[%i] made, not [%i]", i, zox_tst_seeds_each);
}

static int zox_tst_seeds_same(const ZoxTstSeeded* a, const ZoxTstSeeded* b) {
    int same = 0;
    for (int i = 0; i < zox_tst_seeds_each; i++) {
        same += float3_equals(a[i].offset, b[i].offset) && float3_equals(a[i].velocity, b[i].velocity) &&
            color_equals(a[i].color, b[i].color) && a[i].life == b[i].life;
    }
    return same;
}

static void zox_tst_particle_seeds_check(ecs* world) {
    ZoxTstSeeded first[zox_tst_seeds_each], other[zox_tst_seeds_each];
    zox_tst_seeds_make(world, 666, first);
    zox_tst_seeds_make(world, 666, other);
    zox_tst_check(zox_tst_seeds_same(first, other) == zox_tst_seeds_each, "the same seed made [%i] of [%i] the same",
        zox_tst_seeds_same(first, other), zox_tst_seeds_each);
    zox_tst_seeds_make(world, 667, other);
    zox_tst_check(!zox_tst_seeds_same(first, other), "another seed made [%i] the same", zox_tst_seeds_same(first, other));
    zox_tst_check(get_particle3_seed(7, 0) != get_particle3_seed(8, 0), "an emitter's next frame has the same seed");
    // two emitters in a table each, by the system: what they let out differs by more than where they are
    entity parents[2];
    for (int i = 0; i < 2; i++) {
        parents[i] = zox_new();
        const entity emitter = spawn_particle3D_emitter(world, parents[i], 1, float3_one, color_white);
        zox_setv(emitter, Position3D, ((float3) { i * 100, 0, 0 }));
    }
    zox_run(world, zox_id(particle3d_emit_system));
    float3 pulls[2] = { { 0 } };
    int made = 0;
    zox_each_begin(Particle3D);
        pulls[zox_getv(e, Position3D).x > 50] = zox_getv(e, Acceleration3D);
        made++;
    zox_each_end();
    zox_tst_check(made == 2, "two emitters made [%i]", made);
    zox_tst_check(!float3_equals(pulls[0], pulls[1]), "two emitters in tables of their own let out the same");
    zox_delete(parents[0]);
    zox_delete(parents[1]);
}
