// tst: block_full_kept, a block placed in a chunk with no place left for its kind (multi_block_full)
//  - its user keeps it, nothing is asked of the chunk and the player is told. With a kind gone from there it goes in
//  - run: bash bsh/tst.sh block_full_kept
#define zox_tst_bfk_depth 3

static void zox_tst_block_full_check(ecs* world) {
    const entity realm = zox_tst_blocks_manager(world), terrain = zox_new(), chunk = zox_new();
    zox_setv(zox_tst_blocks_add(world, realm, 0, color_white), BlockCollider, zox_block_solid);
    zox_setv(terrain, NodeDepth, zox_tst_bfk_depth);
    zox_setv(terrain, BlockScale, 1);
    ChunkLinks links = { .value = create_int3_hashmap(1) };
    zox_set_ptr(terrain, ChunkLinks, links);
    int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, int3_zero, chunk);
    zox_setv(chunk, NodeDepth, zox_tst_bfk_depth);
    zox_setv(chunk, ChunkPosition, int3_zero);
    zox_set(chunk, VoxelNode, octree_leaf_init(0));
    zox_set(chunk, ChunkBlocks, { 0 });
    zox_set(chunk, VoxelNodeQueue, { 0 });
    initialize_voxel_lock(world, chunk);
    // full of kinds the realm hasn't, its own block is one more
    const chunk_voxels voxels = chunk_voxels_of(world, chunk);
    for (int i = 0; i < 255; i++) {
        set_chunk_voxel(voxels, zox_tst_bfk_depth, (byte3) { i & 7, i >> 3 & 7, i >> 6 }, 300 + i, 1);
    }
    const entity player = zox_new(), user = zox_new(), item = zox_new();
    zox_link(world, user, PlayerLink, player);
    zox_setv(item, Quantity, 2);
    const BlockPlace place = { .terrain = terrain, .realm = realm, .base = { 1, 1, 7 }, .size = { 1, 1, 1 },
        .value = zox_get(realm, BlockLinks)->value[0] };
    zox_set(item, ItemPlaceAim, { place });
    item_place(world, item, user);
    const byte told = zox_has(player, CharacterNotice) ? zox_getv(player, CharacterNotice) : 0;
    zox_tst_check(zox_getv(item, Quantity) == 2 && !zox_get(chunk, VoxelNodeQueue)->count, "it was taken, [%i] of 2 left, [%i] edits",
        zox_getv(item, Quantity), zox_get(chunk, VoxelNodeQueue)->count);
    zox_tst_check(told == character_notice_blocks_full, "the player was told [%i]", told);
    set_chunk_voxel(voxels, zox_tst_bfk_depth, byte3_zero, 0, 0);
    zox_set(item, ItemPlaceAim, { place });
    item_place(world, item, user);
    zox_tst_check(zox_getv(item, Quantity) == 1 && zox_get(chunk, VoxelNodeQueue)->count == 1, "with room it wasn't placed, [%i] left",
        zox_getv(item, Quantity));
    zox_delete(item);
    zox_delete(user);
    zox_delete(player);
    zox_delete(chunk);
    zox_delete(terrain);
    zox_delete(realm);
}
