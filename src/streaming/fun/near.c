// the chunks streaming keeps within terrain_lod_near: what a terrain's loading waits for (sys/stream_end.c)

// how many there are, a circle of columns (int2_distance, like terrain_stream_system)
//  - used to be the full square, its 4 corners never spawn, so Loading never ended for some positions
static inline uint stream_near_chunks(byte height) {
    uint columns = 0;
    for (int x = -terrain_lod_near; x <= terrain_lod_near; x++) {
        for (int z = -terrain_lod_near; z <= terrain_lod_near; z++) {
            columns += int2_distance(int2_zero, (int2) { x, z }) <= terrain_lod_near;
        }
    }
    return columns * (2 * height + 1);
}

// a terrain's near chunks there are, by what each waits for
typedef struct {
    uint loaded;        // meshed, or nothing to mesh
    uint generating;
    uint busy;          // just spawned, its generating not begun (PreInitialize, then Initialize)
    uint meshes;        // a mesh missing, building or uploading
} StreamNearCounts;

// unseen: no camera streams it, its meshes aren't waited for
static StreamNearCounts stream_near_counts(ecs* world, entity terrain, byte unseen) {
    StreamNearCounts counts = { 0 };
    iter it = zox_children(world, terrain);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity chunk = it.entities[i];
            if (!zox_has(chunk, Chunk3) || !zox_has(chunk, RenderDistance) || zox_getv(chunk, RenderDistance) > terrain_lod_near) {
                continue;
            }
            if (zox_has(chunk, Generating)) {
                counts.generating++;
            } else if (zox_has(chunk, PreInitialize) || zox_has(chunk, Initialize)) {
                counts.busy++;
            } else if (!unseen && chunk_meshes_loading(world, chunk)) {
                counts.meshes++;
            } else {
                counts.loaded++;
            }
        }
    }
    return counts;
}
