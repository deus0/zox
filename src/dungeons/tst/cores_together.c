// tst: dungeon_cores_together, many cores on the workers build in one chunk at once (dungeon_block_system): its queue takes them all
//  - 256 cores in a chunk of air, their timers fired every frame, and nothing that empties the queue: a build each a frame, but for the 3 in
//    100 that dig. Unlocked some go missing, or it crashes as the queue grows
//  - run: bash bsh/tst.sh dungeon_cores_together
#define zox_tst_dct_cores 256
#define zox_tst_dct_frames 64
static entity zox_tst_dct_chunk, zox_tst_dct_wall;
static int zox_tst_dct_frame;

static byte zox_tst_dct_ready(ecs* world) {
    if (!zox_tst_dct_frame) {
        const entity terrain = zox_new();
        zox_tst_dct_wall = zox_new();
        zox_setv(terrain, NodeDepth, 4);
        ChunkLinks links = { .value = create_int3_hashmap(8) };
        zox_set_ptr(terrain, ChunkLinks, links);
        zox_tst_dct_chunk = zox_tst_dcb_chunk(world, terrain, int3_zero);
        for (int i = 0; i < zox_tst_dct_cores; i++) {
            zox_tst_dcb_core(world, zox_tst_dct_chunk, zox_tst_dct_wall, (byte3) { 4 + i % 8, 1 + i / 64, 4 + i / 8 % 8 });
        }
    }
    return zox_tst_dct_frame++ >= zox_tst_dct_frames;
}

static void zox_tst_dct_check(ecs* world) {
    const VoxelNodeQueue* queue = zox_get(zox_tst_dct_chunk, VoxelNodeQueue);
    const int asked = zox_tst_dct_cores * zox_tst_dct_frames;
    int wrong = 0;
    for (size_t i = 0; i < queue->count; i++) {
        wrong += queue->ptr[i].value != zox_tst_dct_wall || !byte3_in_bounds(queue->ptr[i].position, byte3_single(16));
    }
    zox_log("[tst] dungeon_cores_together [%i] of [%i] queued", (int) queue->count, asked);
    zox_tst_check(queue->count > asked * 0.96f, "[%i] of [%i] builds are in the queue, 97 in 100 expected", (int) queue->count, asked);
    zox_tst_check(!wrong, "[%i] in the queue aren't what was built", wrong);
}

static void zox_tsts_dungeon_cores_together() {
    zox_tst_add("dungeon_cores_together", zox_tst_dct_ready, zox_tst_dct_check, 20);
}
