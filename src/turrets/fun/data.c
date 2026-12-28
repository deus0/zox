// what's kept of a turret, in its block's data (chunks3 fun/block_data.c), saved with its chunk: its side
//  (BlockClinging), who placed it (BlockPlacer), then once it has any xp its level and xp
#define turret_data_length (2 + 2 * (int) sizeof(float))

typedef struct {
    byte side;
    byte placer;        // 1 + a player's index, as their pals and their journal are kept by; 0 no one's
    float level;
    float experience;
} turret_data;

static turret_data turret_data_of(ecs* world, entity e) {
    turret_data data = { .level = 1 };
    const entity chunk = zox_get_link(world, e, ChunkLink);
    if (!zox_valid(chunk) || !zox_has(chunk, BlockDatas)) {
        return data;
    }
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_read_begin(lock);
    byte length;
    const byte* kept = get_block_data_bytes(zox_get(chunk, BlockDatas), zox_getv(e, VoxelLocalPosition), &length);
    data.side = length ? kept[0] : 0;
    data.placer = length > 1 ? kept[1] : 0;
    if (length == turret_data_length) {
        memcpy(&data.level, &kept[2], sizeof(float));
        memcpy(&data.experience, &kept[2 + sizeof(float)], sizeof(float));
    }
    zox_octree_read_end(lock);
    return data;
}

static void turret_data_keep(ecs* world, entity e, turret_data data) {
    const entity chunk = zox_get_link(world, e, ChunkLink);
    if (!zox_valid(chunk) || !zox_has(chunk, BlockDatas)) {
        return;
    }
    byte kept[turret_data_length] = { data.side, data.placer };
    memcpy(&kept[2], &data.level, sizeof(float));
    memcpy(&kept[2 + sizeof(float)], &data.experience, sizeof(float));
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    set_block_data_bytes(zox_getm(chunk, BlockDatas), zox_getv(e, VoxelLocalPosition), kept, turret_data_length);
    zox_octree_lock_end(lock);
    chunk_edited(world, chunk);
}
