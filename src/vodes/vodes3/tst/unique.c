// tst: vode_unique, a block with a BlockUniqueGraph is one of a kind up close (sys/unique.c, doc/design/blocks.md)
//  - the fixture's single vox block given debris' graph, two of them in the all air chunk (air_chunk.c), near: each shows a
//    model of its own, the two not the same
//  - their chunk further off: both show the shared model again, their own deleted; near again: grown the same as before
//  - Block Res lowered: models of their own again, at it and as big as the shared one
//  - the setting off: the shared model
//  - run: bash bsh/tst.sh vode_unique
static byte zox_tst_vu_stage = 0;
static int zox_tst_vu_frames = 0;
static entity zox_tst_vu_chunk = 0, zox_tst_vu_own[2];
static byte3 zox_tst_vu_at[2];
static byte zox_tst_vu_before;
static uint zox_tst_vu_hash[2];

static uint zox_tst_vu_hash_of(ecs* world, entity model) {
    const byte depth = zox_getv(model, NodeDepth);
    const int length = octree_size(depth);
    const VoxelNode* voxels = zox_get(model, VoxelNode);
    uint hash = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        hash = hash * 31 + (getv_VoxelNode(voxels, depth, (byte3) { x, y, z }) != 0);
    }
    return hash;
}

static entity zox_tst_vu_vode(ecs* world, byte i) {
    const VoxelNode* node = get_VoxelNode(zox_get(zox_tst_vu_chunk, VoxelNode), zox_getv(zox_tst_vu_chunk, NodeDepth), zox_tst_vu_at[i]);
    return node && is_linked_VoxelNode(node) ? get_entity_VoxelNode(node) : 0;
}

// both show models of their own (1), the shared one (0), or not yet either (2)
static byte zox_tst_vu_shown(ecs* world) {
    byte own = 0, shared = 0;
    for (byte i = 0; i < 2; i++) {
        const entity vode = zox_tst_vu_vode(world, i);
        const entity model = zox_valid(vode) ? zox_get_link(world, vode, ModelLink) : 0;
        shared += model == zox_tst_vox_models[zox_tst_vox_single] && !zox_get_link(world, vode, UniqueModelLink);
        own += zox_valid(model) && model == zox_get_link(world, vode, UniqueModelLink);
    }
    return own == 2 ? 1 : shared == 2 ? 0 : 2;
}

static void zox_tst_vu_res(ecs* world, byte res) {
    const entity setting = spawn_setting_byte_slider(world, zox_tst_world_realm, "Block Res", res, block_depth_limits);
    zox_add(setting, SettingBlockRes);
    zox_add(setting, Dirty);
}

byte zox_tst_vode_unique_ready(ecs* world) {
    if (!zox_tst_vu_chunk) {
        const entity chunk = zox_tst_air_chunk(world);
        if (!chunk) {
            return 0;
        }
        zox_link(world, zox_tst_vox_blocks[zox_tst_vox_single], BlockUniqueGraph, block_graph_debris);
        // as a generated model has (a block has no Seed)
        zox_setv(zox_tst_vox_models[zox_tst_vox_single], Seed, 31);
        zox_setv(zox_tst_vox_models[zox_tst_vox_single], Color, ((color) { 120, 100, 80, 255 }));
        const byte half = octree_size(zox_getv(chunk, NodeDepth)) / 2;
        for (byte i = 0; i < 2; i++) {
            zox_tst_vu_at[i] = (byte3) { half + i * 2, half, half };
            a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) {
                .value = zox_tst_vox_value(world, zox_tst_vox_single), .position = zox_tst_vu_at[i] });
        }
        zox_tst_vu_chunk = chunk;
        return 0;
    }
    zox_tst_progress(zox_tst_vu_stage * 10000 + zox_tst_vu_frames++);
    const byte shown = zox_tst_vu_shown(world);
    switch (zox_tst_vu_stage) {
        case 0:
            zox_tst_waiting = "both to show their own models";
            if (shown != 1) {
                return 0;
            }
            for (byte i = 0; i < 2; i++) {
                zox_tst_vu_own[i] = zox_get_link(world, zox_tst_vu_vode(world, i), ModelLink);
                zox_tst_vu_hash[i] = zox_tst_vu_hash_of(world, zox_tst_vu_own[i]);
            }
            zox_tst_check(zox_tst_vu_hash[0] != zox_tst_vu_hash[1], "two side by side grew the same");
            zox_setv(zox_tst_vu_chunk, RenderDistance, vodes_unique_distance);
            break;
        case 1:
            zox_tst_waiting = "further off, the shared model";
            if (shown || zox_alive(zox_tst_vu_own[0]) || zox_alive(zox_tst_vu_own[1])) {
                return 0;
            }
            zox_setv(zox_tst_vu_chunk, RenderDistance, 0);
            break;
        case 2:
            zox_tst_waiting = "near again, their own models";
            if (shown != 1) {
                return 0;
            }
            for (byte i = 0; i < 2; i++) {
                const uint hash = zox_tst_vu_hash_of(world, zox_get_link(world, zox_tst_vu_vode(world, i), ModelLink));
                zox_tst_check(hash == zox_tst_vu_hash[i], "near again [%i] grew another way", i);
            }
            zox_tst_vu_before = block_depth;
            zox_tst_vu_res(world, 2);
            break;
        case 3:
            zox_tst_waiting = "their own models at the lower Block Res";
            if (shown != 1) {
                return 0;
            }
            const entity own = zox_get_link(world, zox_tst_vu_vode(world, 0), ModelLink), shared = zox_tst_vox_models[zox_tst_vox_single];
            const float size = zox_getv(own, BlockScale) * octree_size(zox_getv(own, NodeDepth));
            const float shared_size = zox_getv(shared, BlockScale) * octree_size(zox_getv(shared, NodeDepth));
            zox_tst_check(zox_getv(own, NodeDepth) == 3 && fabsf(size - shared_size) < 0.0001f,
                "at Block Res 2 its own is [%i] deep, [%f] big, the shared [%f]", zox_getv(own, NodeDepth), size, shared_size);
            zox_tst_vu_res(world, zox_tst_vu_before);
            vodes_unique_distance = 0;
            vodes_unique_refresh(world);
            break;
        default:
            zox_tst_waiting = "switched off, the shared model";
            return !shown;
    }
    zox_tst_vu_stage++;
    return 0;
}

void zox_tst_vode_unique_check(ecs* world) {
    zox_tst_check(zox_tst_vu_stage == 4 && !zox_tst_vu_shown(world), "it stopped at stage [%i]", zox_tst_vu_stage);
}

void zox_tsts_vode_unique(ecs* world) {
    (void) world;
    zox_tst_add("vode_unique", zox_tst_vode_unique_ready, zox_tst_vode_unique_check, 30);
}
