// tst: edit_wide_values, a block's entity goes through a chunk's edits whole (VoxelNodeQueue, sys/queue.c)
//  - two put in, one over the other: alike in their low 32 bits (an entity made again where one was), so less than the whole of
//    it anywhere on the way makes the second no edit at all
//  - run: bash bsh/tst.sh edit_wide_values
#define zox_tst_ewv_low ((entity) 300)
#define zox_tst_ewv_wide (zox_tst_ewv_low | (entity) 1 << 32)
static entity zox_tst_ewv_chunk = 0;
static entity zox_tst_ewv_was[2], zox_tst_ewv_held[2];
static byte zox_tst_ewv_edits = 0;

static byte zox_tst_edit_wide_values_ready(ecs* world) {
    const byte3 at = { 1, 2, 3 };
    if (!zox_tst_ewv_chunk) {
        zox_tst_ewv_chunk = zox_new();
        zox_add(zox_tst_ewv_chunk, Chunk3);
        zox_setv(zox_tst_ewv_chunk, NodeDepth, 2);
        zox_set(zox_tst_ewv_chunk, VoxelNode, octree_leaf_init(0));
        zox_set(zox_tst_ewv_chunk, ChunkBlocks, { 0 });
        zox_set(zox_tst_ewv_chunk, VoxelNodeLock, { 0 });
        zox_set(zox_tst_ewv_chunk, VoxelNodeQueue, { 0 });
        return 0;
    }
    const entity e = zox_tst_ewv_chunk;
    VoxelNodeQueue* queue = zox_getm(e, VoxelNodeQueue);
    if (queue->count && queue->ptr[0].state == zox_voxel_queue_post) {
        zox_tst_ewv_was[zox_tst_ewv_edits - 1] = queue->ptr[0].old_value;
        zox_tst_ewv_held[zox_tst_ewv_edits - 1] = chunk_voxel(chunk_voxels_of(world, e), 2, at);
    }
    if (queue->count) {
        return 0;
    }
    if (zox_tst_ewv_edits == 2) {
        return 1;
    }
    a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .position = at, .value = zox_tst_ewv_edits ? zox_tst_ewv_low : zox_tst_ewv_wide });
    zox_tst_ewv_edits++;
    return 0;
}

static void zox_tst_edit_wide_values_check(ecs* world) {
    zox_tst_check(!zox_tst_ewv_was[0] && zox_tst_ewv_held[0] == zox_tst_ewv_wide, "[%lx] put in air is [%lx] there, over [%lx]",
        zox_tst_ewv_wide, zox_tst_ewv_held[0], zox_tst_ewv_was[0]);
    zox_tst_check(zox_tst_ewv_was[1] == zox_tst_ewv_wide && zox_tst_ewv_held[1] == zox_tst_ewv_low,
        "[%lx] put over it is [%lx] there, over [%lx]", zox_tst_ewv_low, zox_tst_ewv_held[1], zox_tst_ewv_was[1]);
    zox_delete(zox_tst_ewv_chunk);
}

void zox_tsts_edit_wide_values(ecs* world) {
    (void) world;
    zox_tst_add("edit_wide_values", zox_tst_edit_wide_values_ready, zox_tst_edit_wide_values_check, 10);
    zox_tst_set_setup("edit_wide_values", NULL, 1);
    zox_tst_set_manual("edit_wide_values");
}
