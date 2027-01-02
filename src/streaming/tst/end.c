// tst: stream_end_gate, the player-facing loading gate waits for every near chunk, not a percentage of them, one just spawned too
static byte zox_tst_stream_gate_old_near;
static byte zox_tst_stream_gate_old_y;

static entity zox_tst_stream_gate_chunk(ecs* world, entity terrain) {
    const entity chunk = zox_new();
    zox_add(chunk, Chunk3);
    zox_setv(chunk, RenderDistance, 0);
    zox_setv(chunk, VoxelNode, 0);
    zox_setv(chunk, VoxelNodeLock, 0);
    zox_set_parent_non_fragment(world, chunk, terrain);
    return chunk;
}

static byte zox_tst_stream_end_gate_ready(ecs* world) {
    static int stage;
    static entity terrain;
    entity last;
    zox_tst_progress(stage);
    if (stage == 0) {
        zox_tst_stream_gate_old_near = terrain_lod_near;
        zox_tst_stream_gate_old_y = world_height_default;
        terrain_lod_near = 2;
        world_height_default = 0;
        terrain = zox_new();
        zox_add(terrain, Loading);
        zox_setv(terrain, TerrainSpawnQueue, 0);
        zox_setv(terrain, StreamLoaded, 0);
        ChunkLinks links = { .value = create_int3_hashmap(1) };
        zox_set_ptr(terrain, ChunkLinks, links);
        for (int i = 0; i < 23; i++) {
            zox_tst_stream_gate_chunk(world, terrain);
        }
        stage++;
        return 0;
    }
    zox_run(world, zox_id(stream_end_system));
    if (stage == 1) {
        zox_tst_check(zox_has(terrain, Loading), "the loading gate ended with only 23 of 25 near chunks visible");
        zox_tst_check(zox_getv(terrain, StreamLoaded) == 23, "[%u] near chunks counted loaded, not 23", zox_getv(terrain, StreamLoaded));
        zox_tst_stream_gate_chunk(world, terrain);
        // the last just spawned: empty and not generating yet, as air that is done
        last = zox_tst_stream_gate_chunk(world, terrain);
        zox_add(last, PreInitialize);
        zox_run(world, zox_id(stream_end_system));
        zox_tst_check(zox_has(terrain, Loading), "a chunk just spawned (PreInitialize) was taken for loaded");
        zox_remove(last, PreInitialize);
        zox_add(last, Initialize);
        zox_run(world, zox_id(stream_end_system));
        zox_tst_check(zox_has(terrain, Loading), "a chunk just spawned (Initialize) was taken for loaded");
        zox_remove(last, Initialize);
        stage++;
        return 0;
    }
    zox_tst_check(!zox_has(terrain, Loading), "the loading gate did not end with all 25 near chunks visible");
    zox_delete(terrain);
    terrain_lod_near = zox_tst_stream_gate_old_near;
    world_height_default = zox_tst_stream_gate_old_y;
    return 1;
}

// tst: stream_end_meshes, a solid chunk isn't visible until its active terrain mesh is built and enabled
static byte zox_tst_stream_end_meshes_ready(ecs* world) {
    static int stage;
    static entity terrain;
    static entity chunk;
    static entity mesh;
    zox_tst_progress(stage);
    if (stage == 0) {
        zox_tst_stream_gate_old_near = terrain_lod_near;
        zox_tst_stream_gate_old_y = world_height_default;
        terrain_lod_near = 0;
        world_height_default = 0;
        terrain = zox_new();
        zox_add(terrain, Loading);
        zox_setv(terrain, TerrainSpawnQueue, 0);
        zox_setv(terrain, StreamLoaded, 0);
        ChunkLinks links = { .value = create_int3_hashmap(1) };
        zox_set_ptr(terrain, ChunkLinks, links);
        chunk = zox_tst_stream_gate_chunk(world, terrain);
        zox_set(chunk, VoxelNode, octree_leaf_init(1));
        stage++;
        return 0;
    }
    zox_run(world, zox_id(stream_end_system));
    if (stage == 1) {
        zox_tst_check(zox_has(terrain, Loading), "a solid chunk with no mesh counted as visible");
        zox_tst_check(zox_getv(terrain, StreamLoaded) == 0, "a solid chunk with no mesh increased the visible count");
        const entity material = zox_new();
        zox_add(material, ChunkMaterial);
        zox_setv(material, BlockMaterial, zox_block_material_solid);
        zox_set_parent_non_fragment(world, material, chunk);
        mesh = zox_new();
        zox_add(mesh, ChunkMesh);
        zox_add(mesh, MeshBuilt);
        zox_add(mesh, Disabled);
        zox_set_parent_non_fragment(world, mesh, material);
        zox_link(world, material, ActiveMesh, mesh);
        stage++;
        return 0;
    }
    if (stage == 2) {
        zox_tst_check(zox_has(terrain, Loading), "a disabled active mesh counted as visible");
        zox_remove(mesh, Disabled);
        stage++;
        return 0;
    }
    zox_tst_check(!zox_has(terrain, Loading), "an enabled built mesh didn't open the loading gate");
    zox_tst_check(zox_getv(terrain, StreamLoaded) == 1, "the enabled built mesh wasn't counted visible");
    zox_delete(terrain);
    terrain_lod_near = zox_tst_stream_gate_old_near;
    world_height_default = zox_tst_stream_gate_old_y;
    return 1;
}

// tst: stream_end_unseen, land with no camera on it is loaded with no meshes (a player with no screen, their own streamer);
//  one camera on it and they are waited for
static byte zox_tst_stream_end_unseen_ready(ecs* world) {
    static entity terrain, streamer;
    if (!terrain) {
        zox_tst_stream_gate_old_near = terrain_lod_near;
        zox_tst_stream_gate_old_y = world_height_default;
        terrain_lod_near = 0;
        world_height_default = 0;
        terrain = zox_new();
        zox_add(terrain, Loading);
        zox_setv(terrain, TerrainSpawnQueue, 0);
        zox_setv(terrain, StreamLoaded, 0);
        ChunkLinks links = { .value = create_int3_hashmap(1) };
        zox_set_ptr(terrain, ChunkLinks, links);
        zox_set(zox_tst_stream_gate_chunk(world, terrain), VoxelNode, octree_leaf_init(1));
        streamer = zox_new();
        zox_add(streamer, Streamer);
        zox_set(streamer, CameraPlanes, { 0 });
        zox_link(world, streamer, StreamLink, terrain);
        return 0;
    }
    zox_run(world, zox_id(stream_end_system));
    zox_tst_check(zox_has(terrain, Loading), "a camera on it, its land was loaded with no mesh");
    zox_remove(streamer, CameraPlanes);
    zox_run(world, zox_id(stream_end_system));
    zox_tst_check(!zox_has(terrain, Loading), "with no camera on it, its land waits for a mesh");
    zox_delete(streamer);
    zox_delete(terrain);
    terrain_lod_near = zox_tst_stream_gate_old_near;
    world_height_default = zox_tst_stream_gate_old_y;
    return 1;
}

static void zox_tst_stream_end_meshes_check(ecs* world) {
    (void) world;
}

static void zox_tst_stream_end_gate_check(ecs* world) {
    (void) world;
}

void zox_tsts_stream_end(ecs* world) {
    (void) world;
    zox_tst_add("stream_end_gate", zox_tst_stream_end_gate_ready, zox_tst_stream_end_gate_check, 30);
    zox_tst_set_setup("stream_end_gate", NULL, 1);
    zox_tst_add("stream_end_meshes", zox_tst_stream_end_meshes_ready, zox_tst_stream_end_meshes_check, 30);
    zox_tst_set_setup("stream_end_meshes", NULL, 1);
    zox_tst_add("stream_end_unseen", zox_tst_stream_end_unseen_ready, zox_tst_stream_end_meshes_check, 30);
    zox_tst_set_setup("stream_end_unseen", NULL, 1);
    zox_tst_set_manual("stream_end_unseen");
}
