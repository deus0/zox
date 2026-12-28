// an emitter's particles as its prefab has them, none yet: what the emitter says of them goes over it
//  - number: which of the frame's emitters it is, for its seed
static Particle3Emission get_particle3_emission(ecs* world, entity emitter, uint number) {
    const entity prefab = get_particle3_prefab(world, emitter);
    return (Particle3Emission) {
        .prefab = prefab,
        .seed = get_particle3_seed(ecs_run_count, number),
        .velocity = zox_getv(prefab, Velocity3D),
        .gravity = zox_getv(prefab, Gravity3D),
        .size = zox_getv(prefab, Scale1),
        .life = float2_single(zox_getv(prefab, DestroyInTime))
    };
}

static inline float3 particle3_seed_range(uint seed, float3 each_way) {
    return (float3) {
        seed_rangef(seed, -each_way.x, each_way.x),
        seed_rangef(seed + 1, -each_way.y, each_way.y),
        seed_rangef(seed + 2, -each_way.z, each_way.z)
    };
}

// the emissions of [prefab] from [first] on, [count] particles in one batch: straight into their table, their values with them
static void spawn_particle3_batch(ecs* world, entity prefab, Particle3Emission* first, const Particle3Emission* end, int count) {
    Position3D* positions = zox_malloc(count * sizeof(Position3D));
    Acceleration3D* accelerations = zox_malloc(count * sizeof(Acceleration3D));
    Velocity3D* velocities = zox_malloc(count * sizeof(Velocity3D));
    Gravity3D* gravities = zox_malloc(count * sizeof(Gravity3D));
    Color* colors = zox_malloc(count * sizeof(Color));
    Brightness* brightnesses = zox_malloc(count * sizeof(Brightness));
    Scale1* sizes = zox_malloc(count * sizeof(Scale1));
    DestroyInTime* lives = zox_malloc(count * sizeof(DestroyInTime));
    int i = 0;
    for (Particle3Emission* emission = first; emission < end; emission++) {
        if (emission->prefab != prefab) {
            continue;
        }
        const float4 tint = color_to_float4(emission->color);
        uint seed = emission->seed;
        for (; emission->count; emission->count--, i++, seed += 11) {
            float4 faded = tint;
            faded.w += seed_rangef(seed + 6, -emission->fade, 0);
            positions[i].value = float3_add(emission->position, particle3_seed_range(seed, emission->bounds));
            accelerations[i].value = particle3_seed_range(seed + 3, emission->acceleration);
            velocities[i].value = float3_add(emission->velocity, particle3_seed_range(seed + 7, emission->spread));
            gravities[i].value = emission->gravity;
            colors[i].value = emission->fade ? float4_to_color(faded) : emission->color;
            brightnesses[i].value = emission->brightness;
            sizes[i].value = emission->size;
            lives[i].value = seed_rangef(seed + 10, emission->life.x, emission->life.y);
        }
    }
    const entity ids[] = { zox_isa_id(prefab), zox_id(Position3D), zox_id(Acceleration3D), zox_id(Velocity3D), zox_id(Gravity3D),
        zox_id(Color), zox_id(Brightness), zox_id(Scale1), zox_id(DestroyInTime) };
    void* data[] = { NULL, positions, accelerations, velocities, gravities, colors, brightnesses, sizes, lives };
    zox_bulk_spawn(world, count, ids, data, sizeof(ids) / sizeof(ids[0]));
    zox_free(positions);
    zox_free(accelerations);
    zox_free(velocities);
    zox_free(gravities);
    zox_free(colors);
    zox_free(brightnesses);
    zox_free(sizes);
    zox_free(lives);
}

// spawns all of them, a batch a prefab: from an immediate system once its iterator is done, or between frames (zox_bulk_spawn).
//  Their counts are 0 after
void spawn_particle3_emissions(ecs* world, Particle3Emission_array_d* emissions) {
    const Particle3Emission* end = emissions->data + emissions->size;
    for (Particle3Emission* first = emissions->data; first < end; first++) {
        int count = 0;
        for (const Particle3Emission* emission = first; emission < end; emission++) {
            count += emission->prefab == first->prefab ? emission->count : 0;
        }
        if (count) {
            spawn_particle3_batch(world, first->prefab, first, end, count);
        }
    }
}
