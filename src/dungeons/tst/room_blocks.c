// tst: dungeon_room_blocks, one room carved into stone (dungeon_boxes_in_chunk): its floor's blocks under it, its ceiling's
//  over it, its walls' round it, none where the stone goes on; a realm with walls alone (dungeon_blocks_of) has them all round
//  - run: bash bsh/tst.sh dungeon_room_blocks
void zox_tst_dungeon_room_blocks_check(ecs* world) {
    const DungeonBox room = { .min = { 5, 5, 5 }, .size = { 6, 4, 6 }, .wall = 2 };
    const entity realm = zox_new(), floor = zox_new(), ceiling = zox_new(), wall = zox_new(), stone = zox_new();
    const entity blocks[][2] = { { wall, zox_id(BlockDungeonBricks) },
        { floor, zox_id(BlockDungeonFloor) }, { ceiling, zox_id(BlockDungeonCeiling) } };
    for (byte i = 0; i < 3; i++) {
        zox_add_id(blocks[i][0], blocks[i][1]);
        zox_set_parent(world, blocks[i][0], realm);
    }
    for (byte alone = 0; alone < 2; alone++) {
        if (alone) {
            zox_delete(floor);
            zox_delete(ceiling);
        }
        VoxelNode tree = octree_leaf_init(0);
        ChunkBlocks list = { 0 };
        const chunk_voxels node = { &tree, &list };
        set_chunk_voxel(node, 0, byte3_zero, stone, 0);
        dungeon_boxes_in_chunk(node, 4, int3_zero, 1, 16, &room, 1, dungeon_blocks_of(world, realm));
        int wrong = 0;
        for (int x = 0; x < 16; x++) for (int y = 0; y < 16; y++) for (int z = 0; z < 16; z++) {
            const byte over = x >= 5 && x < 11 && z >= 5 && z < 11, round = x >= 3 && x < 13 && z >= 3 && z < 13 && y >= 3 && y < 11;
            const entity expected = !round ? stone : !over ? wall : y < 5 ? (alone ? wall : floor) : y < 9 ? 0 : alone ? wall : ceiling;
            wrong += chunk_voxel(node, 4, (byte3) { x, y, z }) != expected;
        }
        zox_tst_check(!wrong, "[%i] blocks wrong of a room's [%s]", wrong, alone ? "with walls alone" : "with a floor and a ceiling");
        collapse_VoxelNode(&tree);
        dispose_ChunkBlocks(&list);
    }
    zox_delete(stone);
    zox_delete(realm);
}
