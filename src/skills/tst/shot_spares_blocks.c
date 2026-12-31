// tst: shot_spares_blocks, two shots falling on two blocks of an air chunk (air_chunk.c), each enough to break one
//  - the one whose skill spares blocks (SkillSparesBlocks) ends at its block and leaves it, the other's block breaks
//  - run: bash bsh/tst.sh shot_spares_blocks
#define zox_tst_spares_damage 1000.0f
typedef struct {
    byte is_shot;
    entity shots[2];    // the first's skill spares blocks
} zox_tst_spares;
zoxc(TstSpares, zox_tst_spares);

static inline byte3 zox_tst_spares_at(byte i) {
    return (byte3) { 4 + 6 * i, 4, 8 };
}

static byte zox_tst_spares_voxel(ecs* world, byte i) {
    const entity chunk = zox_tst_air_chunk(world);
    return chunk_voxel(chunk_voxels_of(world, chunk), zox_getv(chunk, NodeDepth), zox_tst_spares_at(i));
}

static void zox_tst_spares_shoot(ecs* world, zox_tst_spares* t, entity chunk) {
    const entity user = zox_new();
    zox_set_link(world, user, TerrainLink, zox_tst_world_terrain);
    for (byte i = 0; i < 2; i++) {
        const entity skill = zox_new();
        if (!i) {
            zox_add(skill, SkillSparesBlocks);
        }
        const float3 from = zox_tst_air_position(world, chunk, float3_add(byte3_to_float3(zox_tst_spares_at(i)), (float3) { 0, 2, 0 }));
        t->shots[i] = spawn_projectile(world, prefab_projectile, user, skill, from,
            quaternion_from_between_vectors((float3) { 0, 0, -1 }, float3_down), 0.1f, 4, zox_tst_spares_damage, color_white);
    }
    t->is_shot = 1;
}

static byte zox_tst_shot_spares_blocks_ready(ecs* world) {
    zox_tst_step(1 / 60.0);
    if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady)) {
        return 0;       // a shot is a cube, it has a shader
    }
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    if (!zox_has(zox_tst_world_realm, TstSpares)) {
        const entity block = zox_tst_blocks_add(world, zox_tst_world_realm, zox_block_material_solid, color_white);
        for (byte i = 0; i < 2; i++) {
            a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = zox_getv(block, BlockIndex),
                .position = zox_tst_spares_at(i) });
        }
        zox_setv(zox_tst_world_realm, TstSpares, ((zox_tst_spares) { 0 }));
        return 0;
    }
    zox_tst_spares* t = &zox_getm(zox_tst_world_realm, TstSpares)->value;
    zox_tst_waiting = "both blocks";
    if (!t->is_shot) {
        if (zox_tst_spares_voxel(world, 0) && zox_tst_spares_voxel(world, 1)) {
            zox_tst_spares_shoot(world, t, chunk);
        }
        return 0;
    }
    zox_tst_waiting = "both shots over, the second's block broken";
    return !zox_valid(t->shots[0]) && !zox_valid(t->shots[1]) && !zox_tst_spares_voxel(world, 1);
}

static void zox_tst_shot_spares_blocks_check(ecs* world) {
    zox_tst_check(zox_tst_spares_voxel(world, 0), "a shot that spares blocks broke one");
}

void zox_tsts_shot_spares_blocks(ecs* world) {
    zoxd(TstSpares);
    zox_tst_add("shot_spares_blocks", zox_tst_shot_spares_blocks_ready, zox_tst_shot_spares_blocks_check, 30);
    zox_tst_set_app("shot_spares_blocks");
    zox_tst_set_setup("shot_spares_blocks", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_manual("shot_spares_blocks");     // new ones are by hand first (doc/engine/tests.md)
}
