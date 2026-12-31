// tst: chunk_blocks, a chunk's voxels are places in its own list of its realm's blocks (fun/chunk_voxels.c)
//  - two chunks side by side whose lists differ: the same block at another place in each, read the same alone, across their
//    border and in a grid of both. A grid of 400 kinds from two
//  - a coarse lod is its voxels' commonest block
//  - a chunk of 255 kinds and air refuses one more, takes one it has, and that one once another's gone. The rest read as before
//  - run: bash bsh/tst.sh chunk_blocks
#define zox_tst_cb_depth 3
#define zox_tst_cb_block 300
#define zox_tst_cb_volume (octree_length * octree_length * octree_length)

static byte3 zox_tst_cb_at(int i) {
    return (byte3) { i & 7, i >> 3 & 7, i >> 6 };
}

static void zox_tst_cb_free(chunk_voxels voxels) {
    collapse_VoxelNode(voxels.tree);
    dispose_ChunkBlocks(voxels.blocks);
}

static void zox_tst_chunk_blocks_beside() {
    VoxelNode trees[2] = { 0 };
    ChunkBlocks lists[2] = { { 0 } };
    const chunk_voxels left = { &trees[0], &lists[0] }, right = { &trees[1], &lists[1] };
    const byte3 end = { 7, 2, 3 }, start = { 0, 2, 3 };
    set_chunk_voxel(left, zox_tst_cb_depth, end, zox_tst_cb_block, 1);
    set_chunk_voxel(right, zox_tst_cb_depth, (byte3) { 4, 4, 4 }, 7, 1);
    set_chunk_voxel(right, zox_tst_cb_depth, start, zox_tst_cb_block, 1);
    zox_tst_check(getv_VoxelNode(left.tree, zox_tst_cb_depth, end) == 1 && getv_VoxelNode(right.tree, zox_tst_cb_depth, start) == 2,
        "its places are [%i] and [%i]", getv_VoxelNode(left.tree, zox_tst_cb_depth, end), getv_VoxelNode(right.tree, zox_tst_cb_depth, start));
    chunk_voxels beside[6] = { { NULL } };
    beside[direction_right] = right;
    const entity across = chunk_voxel_beside(left, beside, direction_right, end, zox_tst_cb_depth);
    zox_tst_check(chunk_voxel(left, zox_tst_cb_depth, end) == zox_tst_cb_block && across == zox_tst_cb_block,
        "it reads [%i], [%i] across", chunk_voxel(left, zox_tst_cb_depth, end), across);
    // as a mesh's grid has them: both in one, a side of 16
    ChunkBlocks kinds = { 0 };
    ushort* grid = calloc(16 * 16 * 16, sizeof(ushort));
    chunk_voxels_fill(left, zox_tst_cb_depth, zox_tst_cb_depth, int3_zero, grid, 16, &kinds);
    chunk_voxels_fill(right, zox_tst_cb_depth, zox_tst_cb_depth, (int3) { 8, 0, 0 }, grid, 16, &kinds);
    const int row = 2 * 16 + 3;
    const entity last = kinds.value[grid[7 * 256 + row]], first = kinds.value[grid[8 * 256 + row]], other = kinds.value[grid[12 * 256 + 4 * 16 + 4]];
    zox_tst_check(last == zox_tst_cb_block && first == zox_tst_cb_block && other == 7 && kinds.length == 3,
        "in a grid it's [%i], [%i] and [%i], of [%i] kinds", last, first, other, kinds.length);
    free(grid);
    dispose_ChunkBlocks(&kinds);
    zox_tst_cb_free(left);
    zox_tst_cb_free(right);
}

// two chunks of 200 kinds, none the same, in one grid: more places than a byte has
static void zox_tst_chunk_blocks_grid() {
    VoxelNode trees[2] = { 0 };
    ChunkBlocks lists[2] = { { 0 } }, kinds = { 0 };
    ushort* grid = calloc(16 * 16 * 16, sizeof(ushort));
    for (int c = 0; c < 2; c++) {
        const chunk_voxels voxels = { &trees[c], &lists[c] };
        for (int i = 0; i < zox_tst_cb_volume; i++) {
            set_chunk_voxel(voxels, zox_tst_cb_depth, zox_tst_cb_at(i), 1 + c * 200 + i % 200, 1);
        }
        chunk_voxels_fill(voxels, zox_tst_cb_depth, zox_tst_cb_depth, (int3) { c * 8, 0, 0 }, grid, 16, &kinds);
    }
    int wrong = 0;
    for (int i = 0; i < zox_tst_cb_volume * 2; i++) {
        const byte3 at = zox_tst_cb_at(i % zox_tst_cb_volume);
        const int c = i / zox_tst_cb_volume;
        wrong += kinds.value[grid[((at.x + c * 8) * 16 + at.y) * 16 + at.z]] != 1 + c * 200 + i % zox_tst_cb_volume % 200;
    }
    zox_tst_check(!wrong && kinds.length == 401, "[%i] cells of a grid of [%i] kinds aren't their block", wrong, kinds.length);
    free(grid);
    dispose_ChunkBlocks(&kinds);
    for (int c = 0; c < 2; c++) {
        zox_tst_cb_free((chunk_voxels) { &trees[c], &lists[c] });
    }
}

static void zox_tst_chunk_blocks_coarse() {
    VoxelNode tree = octree_leaf_init(0);
    ChunkBlocks list = { 0 };
    const chunk_voxels voxels = { &tree, &list };
    for (int i = 0; i < octree_length; i++) {
        set_chunk_voxel(voxels, 1, octree_positions[i], i < 3 ? 7 : zox_tst_cb_block, 1);
    }
    optimize_VoxelNode(voxels.tree);
    zox_tst_check(chunk_voxel(voxels, 0, byte3_zero) == zox_tst_cb_block, "three [7] and five [%i] are [%i] coarse", zox_tst_cb_block,
        chunk_voxel(voxels, 0, byte3_zero));
    zox_tst_cb_free(voxels);
}

static void zox_tst_chunk_blocks_check(ecs* world) {
    (void) world;
    zox_tst_chunk_blocks_beside();
    zox_tst_chunk_blocks_grid();
    zox_tst_chunk_blocks_coarse();
    VoxelNode tree = octree_leaf_init(0);
    ChunkBlocks list = { 0 };
    const chunk_voxels voxels = { &tree, &list };
    const entity more = zox_tst_cb_block + 255;
    for (int i = 0; i < 255; i++) {
        set_chunk_voxel(voxels, zox_tst_cb_depth, zox_tst_cb_at(i), zox_tst_cb_block + i, 1);
    }
    const byte3 free_at = zox_tst_cb_at(400);
    zox_tst_check(!chunk_takes_blocks(voxels, &more, 1) && !set_chunk_voxel(voxels, zox_tst_cb_depth, free_at, more, 0) &&
        !chunk_voxel(voxels, zox_tst_cb_depth, free_at), "a 256th kind went in, [%i] there", chunk_voxel(voxels, zox_tst_cb_depth, free_at));
    const entity had = zox_tst_cb_block + 9;
    zox_tst_check(chunk_takes_blocks(voxels, &had, 1) && set_chunk_voxel(voxels, zox_tst_cb_depth, free_at, had, 0),
        "a kind it has was refused");
    // one kind gone: its place is the new one's
    set_chunk_voxel(voxels, zox_tst_cb_depth, zox_tst_cb_at(20), 0, 0);
    const entity two[] = { more, more + 1 };
    zox_tst_check(!chunk_takes_blocks(voxels, two, 2), "it takes two kinds with one place left");
    zox_tst_check(chunk_takes_blocks(voxels, &more, 1) && set_chunk_voxel(voxels, zox_tst_cb_depth, free_at, more, 0),
        "refused with a place left");
    int wrong = 0;
    for (int i = 0; i < zox_tst_cb_volume; i++) {
        const entity block = i == 400 ? more : i < 255 && i != 20 ? zox_tst_cb_block + i : 0;
        wrong += chunk_voxel(voxels, zox_tst_cb_depth, zox_tst_cb_at(i)) != block;
    }
    zox_tst_check(!wrong, "[%i] voxels are another block after it", wrong);
    zox_tst_cb_free(voxels);
}

// tst: chunk_blocks_full, an edit whose kind has no place left in its chunk (sys/queue.c)
//  - nothing is there and nobody hears of it (zox_voxel_queue_post), then it goes in once another kind's gone
//  - run: bash bsh/tst.sh chunk_blocks_full
static entity zox_tst_cbf_chunk = 0;
static byte zox_tst_cbf_edits = 0, zox_tst_cbf_heard[3] = { 0 };
static entity zox_tst_cbf_there[3];

static byte zox_tst_chunk_blocks_full_ready(ecs* world) {
    const byte3 at = zox_tst_cb_at(400), other = zox_tst_cb_at(20);
    if (!zox_tst_cbf_chunk) {
        const entity e = zox_tst_cbf_chunk = zox_new();
        zox_add(e, Chunk3);
        zox_setv(e, NodeDepth, zox_tst_cb_depth);
        zox_set(e, VoxelNode, octree_leaf_init(0));
        zox_set(e, ChunkBlocks, { 0 });
        zox_set(e, VoxelNodeLock, { 0 });
        zox_set(e, VoxelNodeQueue, { 0 });
        const chunk_voxels voxels = chunk_voxels_of(world, e);
        for (int i = 0; i < 255; i++) {
            set_chunk_voxel(voxels, zox_tst_cb_depth, zox_tst_cb_at(i), zox_tst_cb_block + i, 1);
        }
        return 0;
    }
    const entity e = zox_tst_cbf_chunk;
    VoxelNodeQueue* queue = zox_getm(e, VoxelNodeQueue);
    if (queue->count) {
        zox_tst_cbf_heard[zox_tst_cbf_edits - 1] |= queue->ptr[0].state == zox_voxel_queue_post;
        return 0;
    }
    if (zox_tst_cbf_edits) {
        zox_tst_cbf_there[zox_tst_cbf_edits - 1] = chunk_voxel(chunk_voxels_of(world, e), zox_tst_cb_depth, at);
    }
    if (zox_tst_cbf_edits == 3) {
        return 1;
    }
    const byte clears = zox_tst_cbf_edits == 1;
    a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .position = clears ? other : at, .value = clears ? 0 : zox_tst_cb_block + 255 });
    zox_tst_cbf_edits++;
    return 0;
}

static void zox_tst_chunk_blocks_full_check(ecs* world) {
    zox_tst_check(!zox_tst_cbf_there[0] && !zox_tst_cbf_heard[0], "the 256th kind is [%i] there, heard of [%i]", zox_tst_cbf_there[0],
        zox_tst_cbf_heard[0]);
    zox_tst_check(zox_tst_cbf_heard[1] && zox_tst_cbf_heard[2] && zox_tst_cbf_there[2] == zox_tst_cb_block + 255,
        "with another gone it's [%i] there", zox_tst_cbf_there[2]);
    zox_delete(zox_tst_cbf_chunk);
}

// tst: chunk_blocks_workers, workers that write and read one chunk at once, all under its VoxelNodeLock: its list grows, is
//  gone through and moves in memory under it too
//  - 16 writers of 8 voxels and 20 kinds each: 320 kinds go through a list of 255 (the lock taken out, voxels read as others')
//  - run: bash bsh/tst.sh chunk_blocks_workers --module (one thread in the reloading program)
#define zox_tst_cbw_writers 16
#define zox_tst_cbw_turns 2000
zox_tag(ZoxTstChunkWriter);
static entity zox_tst_cbw_chunk = 0;
static int zox_tst_cbw_wrong = 0, zox_tst_cbw_frames = 0;

static void zox_tst_chunk_writers_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const int writer = zox_getv(e, ChunkPosition).x;
        const chunk_voxels voxels = chunk_voxels_of(world, zox_tst_cbw_chunk);
        spinlock* lock = zox_octree_lock(world, zox_tst_cbw_chunk);
        entity mine[8] = { 0 };
        for (int turn = 0; turn < zox_tst_cbw_turns; turn++) {
            const int k = turn & 7, seen = (turn * 5 + 3) & 7;
            mine[k] = zox_tst_cb_block + writer * 20 + turn % 20;
            zox_octree_lock_begin(lock);
            const byte set = set_chunk_voxel(voxels, zox_tst_cb_depth, zox_tst_cb_at(writer * 8 + k), mine[k], 0);
            zox_octree_lock_end(lock);
            zox_octree_read_begin(lock);
            const entity is = chunk_voxel(voxels, zox_tst_cb_depth, zox_tst_cb_at(writer * 8 + seen));
            zox_octree_read_end(lock);
            if (!set || (mine[seen] && is != mine[seen])) {
                __atomic_add_fetch(&zox_tst_cbw_wrong, 1, __ATOMIC_RELAXED);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(zox_tst_chunk_writers_system);

static byte zox_tst_chunk_blocks_workers_ready(ecs* world) {
    if (!zox_tst_cbw_chunk) {
        const entity chunk = zox_tst_cbw_chunk = zox_new();
        zox_set(chunk, VoxelNode, octree_leaf_init(0));
        zox_set(chunk, ChunkBlocks, { 0 });
        initialize_voxel_lock(world, chunk);
        for (int i = 0; i < zox_tst_cbw_writers; i++) {
            const entity e = zox_new();
            zox_setv(e, ChunkPosition, ((int3) { i, 0, 0 }));
            zox_set_parent(world, e, chunk);
            zox_add(e, ZoxTstChunkWriter);
        }
        return 0;
    }
    return ++zox_tst_cbw_frames == 5;
}

static void zox_tst_chunk_blocks_workers_check(ecs* world) {
    const int kinds = zox_get(zox_tst_cbw_chunk, ChunkBlocks)->length;
    zox_tst_check(!zox_tst_cbw_wrong, "[%i] of [%i] voxels weren't their writer's", zox_tst_cbw_wrong,
        zox_tst_cbw_frames * zox_tst_cbw_writers * zox_tst_cbw_turns);
    zox_tst_check(kinds > 1 && kinds <= chunk_places_max, "its list has [%i]", kinds);
    zox_delete(zox_tst_cbw_chunk);
}

// tst: block_deleted, a chunk still holds a block that's deleted: it's air there, the one beside it is still itself
//  - bare: a terrain of one chunk, two blocks in it, and nothing where there's no chunk
//  - run: bash bsh/tst.sh block_deleted
static void zox_tst_block_deleted_check(ecs* world) {
    const entity terrain = zox_new(), chunk = zox_new(), gone = zox_new(), kept = zox_new();
    zox_setv(terrain, NodeDepth, zox_tst_cb_depth);
    ChunkLinks links = { .value = create_int3_hashmap(1) };
    zox_set_ptr(terrain, ChunkLinks, links);
    int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, int3_zero, chunk);
    zox_set(chunk, VoxelNode, octree_leaf_init(0));
    zox_set(chunk, ChunkBlocks, { 0 });
    initialize_voxel_lock(world, chunk);
    const chunk_voxels voxels = chunk_voxels_of(world, chunk);
    set_chunk_voxel(voxels, zox_tst_cb_depth, (byte3) { 1, 0, 0 }, gone, 0);
    set_chunk_voxel(voxels, zox_tst_cb_depth, (byte3) { 2, 0, 0 }, kept, 0);
    const int3 at = { 1, 0, 0 }, beside = { 2, 0, 0 };
    zox_tst_check(terrain_voxel_at(world, terrain, at) == gone, "it wasn't there to begin with");
    zox_delete(gone);
    entity block;
    zox_tst_check(terrain_voxel_known(world, terrain, at, &block) && !block, "a deleted block is [%lu] there still", block);
    zox_tst_check(terrain_voxel_at(world, terrain, beside) == kept, "the one beside it went too");
    zox_tst_check(!terrain_voxel_known(world, terrain, (int3) { -1, 0, 0 }, &block) && !block, "there's a block where there's no chunk");
    zox_delete(kept);
    zox_delete(chunk);
    zox_delete(terrain);
}

void zox_tsts_chunk_blocks(ecs* world) {
    zoxd_tag(ZoxTstChunkWriter);
    zox_system(
        zox_tst_chunk_writers_system,
        zoxp_update,
        [none] ZoxTstChunkWriter
    );
    zox_tst_add("chunk_blocks", zox_tst_maths_ready, zox_tst_chunk_blocks_check, 10);
    zox_tst_add("block_deleted", zox_tst_maths_ready, zox_tst_block_deleted_check, 10);
    zox_tst_add("chunk_blocks_full", zox_tst_chunk_blocks_full_ready, zox_tst_chunk_blocks_full_check, 10);
    zox_tst_add("chunk_blocks_workers", zox_tst_chunk_blocks_workers_ready, zox_tst_chunk_blocks_workers_check, 20);
    static const char* tests[] = { "chunk_blocks", "chunk_blocks_full", "chunk_blocks_workers" };
    for (byte i = 0; i < 3; i++) {
        zox_tst_set_setup(tests[i], NULL, 1);
        zox_tst_set_manual(tests[i]);
    }
}
