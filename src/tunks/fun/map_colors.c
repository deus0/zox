// whether a tunk has its top down colours (TunkMapColors) to read, asks it for them if not (any thread: a tag, the tunk makes its own)
//  - the maps (maps/sys/view.c) and map pieces (tunk_texture_system) read them, cleared when its chunks change
//  - being made (TunkMapColorsAsked on) they aren't read: another worker can be writing them
byte tunk_map_colors_ask(ecs* world, entity tunk) {
    if (!zox_valid(tunk) || !zox_has(tunk, TunkMapColors) || zox_has(tunk, TunkMapColorsAsked)) {
        return 0;
    }
    if (zox_get(tunk, TunkMapColors)->length) {
        return 1;
    }
    if (zox_has(tunk, Tunk) && zox_has(tunk, Chunk3Stack)) {
        zox_add(tunk, TunkMapColorsAsked);
    }
    return 0;
}

// makes a tunk's colours from its chunks: in each column the first block from the top, its colour shaded by its height,
//  unflipped (x + z * side). Returns 0 while a chunk of it still generates
#define tunk_map_color_boost 0.5f
static byte tunk_map_colors_make(ecs* world, const Chunk3Stack* stack, TunkMapColors* cache) {
    if (!stack->length) {
        return 0;
    }
    chunk_voxels stackv[stack->length];
    byte chunk_depth = 0;
    for (int k = stack->length - 1; k >= 0; k--) {
        const entity chunk = stack->value[k];
        stackv[k] = (chunk_voxels) { NULL };
        if (!zox_valid(chunk)) {
            continue;
        }
        if (zox_has(chunk, Generating)) {
            return 0;
        }
        stackv[k] = chunk_voxels_of(world, chunk);
        chunk_depth = zox_getv(chunk, NodeDepth);
    }
    const int side = powers_of_two[chunk_depth];
    const float height_div = (stack->length - 1) * side;
    resize_TunkMapColors(cache, side * side);
    // the chunk octrees read locked: a combine frees their nodes while walked (thread_safety.md)
    spinlock* locks[stack->length];
    int locks_count = 0;
    for (int k = 0; k < stack->length; k++) {
        locks_count = zox_octree_locks_add(locks, locks_count, zox_octree_lock(world, stack->value[k]));
    }
    zox_octree_locks_read_begin(locks, locks_count);
    byte3 position = byte3_zero;
    for (position.x = 0; position.x < side; position.x++) {
        for (position.z = 0; position.z < side; position.z++) {
            // from the top of the world, down to the first block
            entity top_voxel = 0;
            int top_height = 255;
            for (int k = stack->length - 1; k >= 0 && !top_voxel; k--) {
                if (!stackv[k].tree) {
                    continue;
                }
                for (sbyte y = side - 1; y >= 0; y--) {
                    position.y = y;
                    const entity voxel = chunk_voxel(stackv[k], chunk_depth, position);
                    if (zox_valid(voxel)) {
                        top_voxel = voxel;
                        top_height = k * side + y;
                        break;
                    }
                }
            }
            const color block_color = top_voxel ? zox_getv(top_voxel, Color) : color_black;
            cache->value[position.x + position.z * side] =
                color_multiply_float(block_color, top_height / height_div + tunk_map_color_boost);
        }
    }
    zox_octree_locks_read_end(locks, locks_count);
    return 1;
}

// a terrain's maps redraw
static void tunk_maps_changed(ecs* world, entity terrain) {
    zox_setv(terrain, TunkMapsVersion, (zox_has(terrain, TunkMapsVersion) ? zox_getv(terrain, TunkMapsVersion) : 0) + 1);
}

// a tunk's colours made (TunkMapColorsAsked off): its terrain's maps redraw
void tunk_map_colors_made(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity terrain = zox_get_parent(world, it->entities[i]);
        if (zox_valid(terrain)) {
            tunk_maps_changed(world, terrain);
        }
    }
}

// a chunk's voxels changed (VoxelNodeDirty): its tunk's colours are made again, its terrain's maps redraw
void tunk_map_colors_dirty(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity terrain = zox_get_parent(world, e);
        if (!zox_valid(terrain) || !zox_has(terrain, TunkLinks) || !zox_has(e, ChunkPosition)) {
            continue;
        }
        const int3 position = zox_getv(e, ChunkPosition);
        const entity tunk = int2_hashmap_get(zox_get(terrain, TunkLinks)->value, (int2) { position.x, position.z });
        if (!zox_valid(tunk) || !zox_has(tunk, TunkMapColors) || !zox_get(tunk, TunkMapColors)->length) {
            continue;
        }
        TunkMapColors* cache = zox_getm(tunk, TunkMapColors);
        resize_TunkMapColors(cache, 0);
        tunk_maps_changed(world, terrain);
    }
}
