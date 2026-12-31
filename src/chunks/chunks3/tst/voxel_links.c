// a chunk's links counted, for tests here and in modules above (items)

// how many links a chunk holds, valid: how many of them are to valid entities
uint zox_tst_voxel_links_count(ecs* world, entity chunk, uint* valid) {
    *valid = 0;
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelLinks)) {
        return 0;
    }
    uint count = 0;
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_read_begin(lock);
    const byte3_hashmap* map = zox_getv(chunk, VoxelLinks);
    for (uint b = 0; map && b < map->size; b++) {
        for (const byte3_hashmap_pair* pair = map->data[b]; pair; pair = pair->next) {
            count++;
            *valid += zox_valid(pair->value);
        }
    }
    zox_octree_read_end(lock);
    return count;
}

// the bytes a chunk's links take past their pointer, malloc's own share left out: the table, its buckets, a pair each
uint zox_tst_voxel_links_bytes(ecs* world, entity chunk) {
    uint valid;
    const uint count = zox_tst_voxel_links_count(world, chunk, &valid);
    const byte3_hashmap* map = zox_valid(chunk) && zox_has(chunk, VoxelLinks) ? zox_getv(chunk, VoxelLinks) : NULL;
    return !map ? 0 : sizeof(byte3_hashmap) + map->size * sizeof(byte3_hashmap_pair*) + count * sizeof(byte3_hashmap_pair);
}

// tst: voxel_links, a voxel's entity is found by its place whatever happens to the tree beside it (fun/voxel_links.c)
//  - 64 links a voxel apart (more than its buckets), as plants, doors and torches have
//  - kept through edits beside them, the tree reduced to a node, the chunk coarser and back
//  - one let go leaves the rest
//  - every voxel of a chunk 16 a side can hold one
//  - run: bash bsh/tst.sh voxel_links
#define zox_tst_vk_depth 4
#define zox_tst_vk_count 64
static entity zox_tst_vk_chunk = 0, zox_tst_vk_vodes[zox_tst_vk_count];

static byte3 zox_tst_vk_at(int i) {
    return (byte3) { (i & 3) * 5, (i >> 2 & 3) * 5, (i >> 4) * 5 };
}

static byte zox_tst_voxel_links_ready(ecs* world) {
    if (zox_tst_vk_chunk) {
        return 1;
    }
    const entity e = zox_tst_vk_chunk = zox_new();
    zox_setv(e, VoxelNode, 0);
    zox_setv(e, ChunkBlocks, 0);
    zox_setv(e, VoxelLinks, NULL);
    zox_setv(e, VoxelNodeLock, 0);
    for (int i = 0; i < zox_tst_vk_count; i++) {
        zox_tst_vk_vodes[i] = zox_new();
    }
    return 0;
}

// how many aren't found at their voxel, or are found beside it
static int zox_tst_vk_wrong(ecs* world, int from) {
    int wrong = 0;
    for (int i = from; i < zox_tst_vk_count; i++) {
        const byte3 at = zox_tst_vk_at(i);
        wrong += chunk_voxel_link(world, zox_tst_vk_chunk, at) != zox_tst_vk_vodes[i];
        wrong += chunk_voxel_link(world, zox_tst_vk_chunk, (byte3) { at.x, at.y ^ 1, at.z }) != 0;
    }
    return wrong;
}

static void zox_tst_voxel_links_check(ecs* world) {
    const entity chunk = zox_tst_vk_chunk;
    const chunk_voxels voxels = chunk_voxels_of(world, chunk);
    uint valid;
    zox_tst_check(!zox_getv(chunk, VoxelLinks) && !chunk_voxel_link(world, chunk, byte3_zero) && !zox_tst_voxel_links_count(world, chunk, &valid),
        "a chunk without a link has a table");
    for (int i = 0; i < zox_tst_vk_count; i++) {
        set_chunk_voxel(voxels, zox_tst_vk_depth, zox_tst_vk_at(i), 40 + i % 4, 0);
        chunk_voxel_set_link(world, chunk, zox_tst_vk_at(i), zox_tst_vk_vodes[i]);
    }
    zox_tst_check(!zox_tst_vk_wrong(world, 0), "[%i] linked wrong", zox_tst_vk_wrong(world, 0));
    for (int i = 0; i < zox_tst_vk_count; i++) {
        const byte3 at = zox_tst_vk_at(i);
        set_chunk_voxel(voxels, zox_tst_vk_depth, (byte3) { at.x ^ 1, at.y, at.z }, 7, 0);
    }
    zox_tst_check(!zox_tst_vk_wrong(world, 0), "[%i] lost by edits beside them", zox_tst_vk_wrong(world, 0));
    collapse_VoxelNode(voxels.tree);        // its voxels gone to one node, as a far chunk's
    zox_tst_check(!zox_tst_vk_wrong(world, 0), "[%i] lost with a coarser tree", zox_tst_vk_wrong(world, 0));
    set_chunk_voxel(voxels, zox_tst_vk_depth, zox_tst_vk_at(5), 41, 0);
    zox_tst_check(!zox_tst_vk_wrong(world, 0), "[%i] lost as it's opened again", zox_tst_vk_wrong(world, 0));
    chunk_voxel_unlink(world, chunk, zox_tst_vk_at(0));
    zox_tst_check(!chunk_voxel_link(world, chunk, zox_tst_vk_at(0)) && !zox_tst_vk_wrong(world, 1) && zox_valid(zox_tst_vk_vodes[0]),
        "one let go is still there, or took [%i] others", zox_tst_vk_wrong(world, 1));
    const uint count = zox_tst_voxel_links_count(world, chunk, &valid);
    zox_tst_check(count == zox_tst_vk_count - 1 && valid == count, "[%u] links, [%u] to an entity", count, valid);
    // each pair's place out of its key, as those who go over them need it
    int wrong = 0;
    const byte3_hashmap* map = zox_getv(chunk, VoxelLinks);
    for (uint b = 0; b < map->size; b++) {
        for (const byte3_hashmap_pair* pair = map->data[b]; pair; pair = pair->next) {
            wrong += chunk_voxel_link(world, chunk, byte3_of_hash(pair->key)) != pair->value;
        }
    }
    zox_tst_check(!wrong, "[%i] keys gave another place", wrong);
    // the most a chunk 16 a side can hold: every voxel its own
    int missing = 0;
    for (int turn = 0; turn < 2; turn++)
    for (int i = 0; i < 4096; i++) {
        const byte3 at = { i >> 8, i >> 4 & 15, i & 15 };
        const entity e = zox_tst_vk_vodes[i * 7 % zox_tst_vk_count];
        if (!turn) {
            chunk_voxel_set_link(world, chunk, at, e);
        } else {
            missing += chunk_voxel_link(world, chunk, at) != e;
        }
    }
    zox_tst_check(!missing && zox_tst_voxel_links_count(world, chunk, &valid) == 4096, "[%i] of 4096 not found, in a full chunk", missing);
    zox_delete(chunk);
}

// tst: voxel_links_workers, workers that link in the same chunks at once: a chunk's lock holds its table, made by the first
//  - every chunk's first link is raced for, so a table made twice loses the links of one
//  - then they find and let go in one chunk
//  - run: bash bsh/tst.sh voxel_links_workers --module chunks (one thread in the reloading program)
#define zox_tst_vkw_writers 16
#define zox_tst_vkw_chunks 2048
#define zox_tst_vkw_turns 4000
zox_tag(ZoxTstLinker);
static entity zox_tst_vkw_at[zox_tst_vkw_chunks];
static int zox_tst_vkw_wrong = 0, zox_tst_vkw_linked = 0;

static void zox_tst_linkers_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const byte writer = zox_getv(e, ChunkPosition).x;
        int wrong = 0;
        for (int c = 0; c < zox_tst_vkw_chunks; c++) {
            chunk_voxel_set_link(world, zox_tst_vkw_at[c], (byte3) { writer, 0, 0 }, e);
        }
        for (int turn = 0; turn < zox_tst_vkw_turns; turn++) {
            const byte3 at = { writer, 1 + turn % 7, 3 };
            chunk_voxel_set_link(world, zox_tst_vkw_at[0], at, e);
            wrong += chunk_voxel_link(world, zox_tst_vkw_at[0], at) != e;
            chunk_voxel_unlink(world, zox_tst_vkw_at[0], at);
            wrong += chunk_voxel_link(world, zox_tst_vkw_at[0], at) != 0;
        }
        __atomic_add_fetch(&zox_tst_vkw_wrong, wrong, __ATOMIC_RELAXED);
        __atomic_add_fetch(&zox_tst_vkw_linked, 1, __ATOMIC_RELEASE);
        zox_remove(e, ZoxTstLinker);
    }
    zox_sys_on_end();
} zoxd_system(zox_tst_linkers_system);

static byte zox_tst_voxel_links_workers_ready(ecs* world) {
    if (!zox_tst_vkw_at[0]) {
        for (int c = 0; c < zox_tst_vkw_chunks; c++) {
            const entity chunk = zox_tst_vkw_at[c] = zox_new();
            zox_setv(chunk, VoxelLinks, NULL);
            initialize_voxel_lock(world, chunk);
        }
        for (int i = 0; i < zox_tst_vkw_writers; i++) {
            const entity e = zox_new();
            zox_setv(e, ChunkPosition, ((int3) { i, 0, 0 }));
            zox_set_parent(world, e, zox_tst_vkw_at[0]);
            zox_add(e, ZoxTstLinker);
        }
        return 0;
    }
    return __atomic_load_n(&zox_tst_vkw_linked, __ATOMIC_ACQUIRE) == zox_tst_vkw_writers;
}

static void zox_tst_voxel_links_workers_check(ecs* world) {
    int lost = 0;
    for (int c = 0; c < zox_tst_vkw_chunks; c++) {
        uint valid;
        lost += zox_tst_vkw_writers - (int) zox_tst_voxel_links_count(world, zox_tst_vkw_at[c], &valid);
        zox_delete(zox_tst_vkw_at[c]);
    }
    zox_tst_check(!lost, "[%i] links lost to a table made twice", lost);
    zox_tst_check(!zox_tst_vkw_wrong, "[%i] links weren't their writer's", zox_tst_vkw_wrong);
}

void zox_tsts_voxel_links(ecs* world) {
    zoxd_tag(ZoxTstLinker);
    zox_system(
        zox_tst_linkers_system,
        zoxp_update,
        [none] ZoxTstLinker
    );
    zox_tst_add("voxel_links", zox_tst_voxel_links_ready, zox_tst_voxel_links_check, 10);
    zox_tst_add("voxel_links_workers", zox_tst_voxel_links_workers_ready, zox_tst_voxel_links_workers_check, 20);
    zox_tst_set_setup("voxel_links", NULL, 1);
    zox_tst_set_setup("voxel_links_workers", NULL, 1);
    zox_tst_set_manual("voxel_links");
    zox_tst_set_manual("voxel_links_workers");
}
