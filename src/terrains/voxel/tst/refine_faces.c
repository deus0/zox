// tst: refine_faces, a chunk refined to voxels its coarse ones didn't have: the faces beside it are its new voxels'
//  - a chunk made coarse has a solid wall against the middle one, made fine the wall isn't there: sampled at each
//    detail, a terrain's coarse voxels aren't always its fine ones made coarse. Then back, a wall only when fine
//  - its side is the same at both depths of the new voxels: the lod swap took that for the same as the old ones', and
//    left the middle chunk's mesh as it was, open (or hidden faces) till it changed for another reason
//  - run: bash bsh/tst.sh refine_faces
byte zox_tst_rf_stage = 0;
#define zox_tst_rf_at ((int3) { 1, 0, 0 })

// the wall is there made coarse (stage 1) or fine (stage 2)
static inline byte zox_tst_rf_wall(byte depth) {
    return (zox_tst_rf_stage == 1) == (depth < terrain_depth);
}

static void zox_tst_rf_generate(ecs* world, entity chunk) {
    const byte depth = zox_getv(chunk, NodeDepth);
    const int length = octree_size(depth);
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    const chunk_voxels voxels = chunk_voxels_of(world, chunk);
    collapse_VoxelNode(voxels.tree);
    *voxels.tree = octree_leaf(0);
    for (int x = zox_tst_rf_wall(depth) ? 0 : length / 2; x < length; x++)
    for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        set_chunk_voxel(voxels, depth, (byte3) { x, y, z }, zox_tst_sf_solid, 1);
    }
    zox_octree_lock_end(lock);
    zox_add(chunk, ChunkUpdate);
    zox_tst_chunk_light_stage(world, chunk);
}

byte zox_tst_refine_faces_ready(ecs* world) {
    const entity chunk = zox_tst_sf_parent ? zox_tst_sf_chunk(zox_tst_rf_at) : 0;
    if (zox_tst_rf_stage && zox_valid(chunk) && zox_has(chunk, Generating) && zox_has(chunk, GenerateChunkLight)) {
        zox_tst_rf_generate(world, chunk);
    }
    zox_tst_waiting = "the chunks to settle";
    if (!zox_tst_sf_ready(world)) {
        return 0;
    }
    if (zox_tst_rf_stage) {
        const byte depth = zox_getv(chunk, NodeDepth);
        zox_tst_seam_result result = { 0 };
        zox_tst_seam_reset();
        zox_tst_seam_check(world, zox_tst_sf_parent, 0, &result);
        zox_tst_seam_reset();
        zox_tst_check(result.pairs == 54, "stage [%i]: [%i] borders", zox_tst_rf_stage, result.pairs);
        zox_tst_check(!result.missing && !result.extra, "a wall %s at depth [%i]: [%i] faces missing beside it, [%i] hidden",
            zox_tst_rf_wall(depth) ? "there" : "gone", depth, result.missing, result.extra);
        if (depth < terrain_depth) {
            // settled coarse: refined, as the stream does as you walk up to it
            zox_setv(chunk, RenderDepth, terrain_depth);
            zox_setv(chunk, ChunkLodDirty, zox_chunk_lod_dirty_start);
            return 0;
        }
    }
    if (zox_tst_rf_stage == 2) {
        return 1;
    }
    zox_tst_rf_stage++;
    chunk3_unload(world, chunk, zox_getm(zox_tst_sf_parent, ChunkLinks), zox_tst_rf_at, 0);
    const entity again = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, zox_tst_sf_parent, zox_tst_rf_at, terrain_depth - 1);
    zox_tst_sf_chunks[zox_tst_sf_index(zox_tst_rf_at)] = again;
    zox_tst_rf_generate(world, again);
    return 0;
}

void zox_tst_refine_faces_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_rf_stage == 2, "stopped at stage [%i]", zox_tst_rf_stage);
}

// no lights: a relight finds a mesh with more faces than it lit and rebuilds it, hiding the fault most times
static void zox_tst_rf_dark_setup() {
    zox_tst_world_setup();
    zox_lighting = 0;
}

void zox_tsts_refine_faces(ecs* world) {
    (void) world;
    zox_tst_add("refine_faces", zox_tst_refine_faces_ready, zox_tst_refine_faces_check, 20);
    zox_tst_set_setup("refine_faces", zox_tst_rf_dark_setup, 1);
}
