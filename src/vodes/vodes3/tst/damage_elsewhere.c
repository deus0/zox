// tst: block_damage_elsewhere, in a realm another machine runs only a player's own hits break blocks: its npcs' and turrets' it's told of
//  - bare: the manual chunk3 parent fixture, its realm run elsewhere. Two blocks hit as hard, one by a player's character and one by an npc:
//    the first goes, the other isn't even cracked
//  - run: bash bsh/tst.sh block_damage_elsewhere
static byte zox_tst_bde_stage = 0;
static const byte3 zox_tst_bde_at[2] = { { 5, 6, 5 }, { 9, 6, 9 } };    // the player's, the npc's

static byte zox_tst_bde_value(ecs* world, byte i) {
    const entity chunk = zox_tst_chunk_at(world, (int3) { 0, 1, 0 });
    return chunk_voxel(chunk_voxels_of(world, chunk), zox_getv(chunk, NodeDepth), zox_tst_bde_at[i]);
}

static byte zox_tst_block_damage_elsewhere_ready(ecs* world) {
    if (!zox_tst_chunk3_parent_ready(world)) {
        return 0;
    }
    const entity chunk = zox_tst_chunk_at(world, (int3) { 0, 1, 0 });
    if (zox_tst_bde_stage == 0) {
        const byte solid = zox_tst_chunks_block(world, zox_block_material_solid, 0);
        for (byte i = 0; i < 2; i++) {
            a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = solid, .position = zox_tst_bde_at[i] });
        }
        zox_add(zox_tst_chunks_realm, RunElsewhere);
        zox_tst_bde_stage = 1;
    } else if (zox_tst_bde_stage == 1) {
        zox_tst_waiting = "two blocks";
        if (!zox_tst_bde_value(world, 0) || !zox_tst_bde_value(world, 1)) {
            return 0;
        }
        const entity character = zox_new();
        zox_link(world, character, PlayerLink, zox_new());
        for (int i = 1; i >= 0; i--) {
            a_BlockDamageQueue(zox_getm(chunk, BlockDamageQueue), (BlockDamageUpdate) { .position = zox_tst_bde_at[i], .damage = 1000,
                .normal = { 0, 1, 0 }, .user = i ? zox_new() : character });
        }
        zox_tst_bde_stage = 2;
    } else {
        zox_tst_waiting = "the player's block broken";
        return !zox_tst_bde_value(world, 0) && !zox_get(chunk, BlockDamageQueue)->count;
    }
    return 0;
}

static void zox_tst_block_damage_elsewhere_check(ecs* world) {
    const entity chunk = zox_tst_chunk_at(world, (int3) { 0, 1, 0 });
    const VoxelNode* leaf = get_VoxelNode(zox_get(chunk, VoxelNode), zox_getv(chunk, NodeDepth), zox_tst_bde_at[1]);
    zox_tst_check(zox_tst_bde_value(world, 1), "an npc's hit broke a block here");
    zox_tst_check(!leaf || !is_linked_VoxelNode(leaf), "an npc's hit cracked a block here");
}
