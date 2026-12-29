// A limp body lying still is left alone (LimbsRest, bodies.c): no muscles, no ground gathered for it, till something moves it
//  - its body moves: its ground's step sees it (terrains collisions)
//  - what it may lie on changes: a chunk it's in or beside is edited
//  - it's limp no more

static void limbs_wake(ecs* world, entity chunk) {
    if (!zox_valid(chunk) || !zox_has(chunk, ChunkEntities)) {
        return;
    }
    const ChunkEntities* entities = zox_get(chunk, ChunkEntities);
    for (int i = 0; i < entities->length; i++) {
        const entity skeleton = zox_valid(entities->value[i]) ? get_skeleton(world, entities->value[i]) : 0;
        if (zox_valid(skeleton) && zox_has(skeleton, LimbsRest)) {
            zox_remove(skeleton, LimbsRest);
        }
    }
}

// a chunk edited: the bodies in it, and those in the ones round it with a limb over its side
void limbs_wake_chunk_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ChunkNeighbors);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ChunkNeighbors, neighbors);
        limbs_wake(world, e);
        for (int j = 0; j < chunk_neighbors_length; j++) {
            limbs_wake(world, neighbors->value[j]);
        }
    }
    zox_sys_on_end();
} zoxd_system(limbs_wake_chunk_system);

// its muscles back
void limbs_wake_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, LimbsRest);
    }
    zox_sys_on_end();
} zoxd_system(limbs_wake_system);
