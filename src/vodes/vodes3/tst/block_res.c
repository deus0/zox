// tst: block_res, Block Res changed: a door's model (a cube two blocks a side, a depth more) and the one placed follow
//  - lowered: the placed one drawn at the lower depth, its model as it was
//  - raised past its model, twice while it's still made: its model ends as one made at the last from the start, as big
//    in the world, every lod of it meshed; the placed one the same entity all along, drawn at it
//  - a solid block's faces are baked again at each
//  - run: bash bsh/tst.sh block_res
static entity zox_tst_br_setting, zox_tst_br_realm, zox_tst_br_chunk, zox_tst_br_model, zox_tst_br_fresh, zox_tst_br_placed,
    zox_tst_br_face;
static byte zox_tst_br_stage, zox_tst_br_before;
static float zox_tst_br_size;

static void zox_tst_br_set(ecs* world, byte res) {
    zox_setm(zox_tst_br_setting, SettingByte, res);
    zox_add(zox_tst_br_setting, Dirty);
}

static float zox_tst_br_model_size(ecs* world, entity model) {
    return zox_getv(model, BlockScale) * octree_size(zox_getv(model, NodeDepth));
}

// one made at Block Res from the start, its voxels only
static entity zox_tst_br_door(ecs* world) {
    const byte depth = block_furniture_depth(1);
    const entity e = spawn_vox_generated_invisible(world, prefab_vox_generated, color_white);
    zox_setv(e, NodeDepth, depth);
    zox_setv(e, ChunkSize, int3_single(octree_size(depth)));
    zox_setv(e, Seed, 666);
    set_block_vox_graph(world, e, block_graph_door);
    return e;
}

static void zox_tst_br_spawn(ecs* world) {
    zox_tst_br_realm = zox_tst_blocks_manager(world);
    zox_tst_br_setting = spawn_setting_byte_slider(world, zox_tst_br_realm, "Block Res", block_depth, block_depth_limits);
    zox_add(zox_tst_br_setting, SettingBlockRes);
    zox_tst_br_before = block_depth;
    zox_tst_br_set(world, 2);
    zox_tst_br_model = spawn_model_lods_generated(world, zox_tst_br_realm, "door", block_graph_door, color_white,
        block_furniture_depth(1), 666);
    const entity door = zox_tst_blocks_add(world, zox_tst_br_realm, zox_block_material_solid, color_white);
    zox_remove(door, BlockBaked);
    zox_setv(door, BlockSize, ((int3) { 1, 2, 1 }));
    zox_link(world, door, BlockPrefabLink, prefab_block_vox_instanced);
    zox_link(world, door, ModelLink, zox_tst_br_model);
    const entity stone = spawn_realm_block_solid(world, prefab_block_baked, zox_tst_br_realm, 666, "stone", color_white,
        spawn_model_stone(world, zox_tst_br_realm, 666, color_white), 0);
    zox_tst_br_face = zox_get_child_by_id(world, stone, zox_id(VoxBakeSide));
    const entity terrain = spawn_terrain(world, zox_tst_br_realm, 666);
    const byte depth = zox_getv(terrain, NodeDepth);
    zox_tst_br_chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, terrain, int3_zero, depth);
    zox_setv(zox_tst_br_chunk, RenderDistance, 0);
    zox_add(zox_tst_br_chunk, CanVodes);
    set_chunk_voxel(chunk_voxels_of(world, zox_tst_br_chunk), depth, byte3_zero, zox_getv(door, BlockIndex), 0);
}

static entity zox_tst_br_linked(ecs* world) {
    const VoxelNode* leaf = get_VoxelNode(zox_get(zox_tst_br_chunk, VoxelNode), zox_getv(zox_tst_br_chunk, NodeDepth), byte3_zero);
    return leaf && is_linked_VoxelNode(leaf) ? get_entity_VoxelNode(leaf) : 0;
}

// the depth the placed door's mesh is at, 255 till it has one
static byte zox_tst_br_shown(ecs* world) {
    const entity mesh = zox_get_link(world, zox_tst_br_placed, InstanceLink);
    return zox_valid(mesh) ? zox_getv(mesh, RenderDepth) : 255;
}

static byte zox_tst_br_made(ecs* world, entity model) {
    if (zox_has(model, Generating) || zox_has(model, VoxelNodeDirty)) {
        return 0;
    }
    iter it = zox_children(world, model);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], VoxLodMesh) && (zox_has(it.entities[i], BuildMesh) || !zox_getv(it.entities[i], MeshRenderCount))) {
                zox_children_end(it);
                return 0;
            }
        }
    }
    return 1;
}

static byte zox_tst_block_res_ready(ecs* world) {
    if (!zox_tst_br_realm) {
        zox_tst_br_spawn(world);
        return 0;
    }
    zox_tst_progress(zox_tst_br_stage);
    zox_tst_waiting = "the door's model and its place";
    if (!zox_tst_br_placed) {
        zox_tst_br_placed = zox_tst_br_linked(world);
        return 0;
    }
    const byte face_ready = !zox_has(zox_tst_br_face, Generating);
    const int face = zox_getv(zox_tst_br_face, TextureSize).x;
    switch (zox_tst_br_stage) {
        case 0:
            if (!zox_tst_br_made(world, zox_tst_br_model) || zox_tst_br_shown(world) == 255 || !face_ready) {
                return 0;
            }
            zox_tst_check(zox_getv(zox_tst_br_model, NodeDepth) == 4 && zox_tst_br_shown(world) == 3 && face == 4,
                "at 2 the door is [%i] deep, drawn at [%i], a face [%i]", zox_getv(zox_tst_br_model, NodeDepth), zox_tst_br_shown(world), face);
            zox_tst_br_size = zox_tst_br_model_size(world, zox_tst_br_model);
            zox_tst_br_set(world, 1);
            break;
        case 1:
            zox_tst_waiting = "the door drawn at 1";
            if (zox_tst_br_shown(world) != 2 || !face_ready) {
                return 0;
            }
            zox_tst_check(zox_getv(zox_tst_br_model, NodeDepth) == 4 && !zox_has(zox_tst_br_model, Generating) && face == 2,
                "lowered, the door is [%i] deep, a face [%i]", zox_getv(zox_tst_br_model, NodeDepth), face);
            zox_tst_br_set(world, 4);
            break;
        case 2:
            zox_tst_check(zox_getv(zox_tst_br_model, NodeDepth) == 6 && zox_tst_br_shown(world) != 255,
                "raised, its model is [%i] deep, or the placed one has no mesh meanwhile", zox_getv(zox_tst_br_model, NodeDepth));
            zox_tst_br_set(world, 6);
            break;
        case 3:
            zox_tst_br_set(world, 4);
            break;
        case 4:
            zox_tst_br_set(world, 6);
            zox_tst_br_fresh = zox_tst_br_door(world);
            break;
        default:
            zox_tst_waiting = "the door made at 6";
            return zox_tst_br_made(world, zox_tst_br_model) && zox_tst_br_made(world, zox_tst_br_fresh) && face_ready &&
                zox_tst_br_shown(world) == 7;
    }
    zox_tst_br_stage++;
    return 0;
}

static void zox_tst_block_res_check(ecs* world) {
    const byte depth = zox_getv(zox_tst_br_model, NodeDepth), fresh = zox_getv(zox_tst_br_fresh, NodeDepth);
    zox_tst_check(depth == 7 && depth == fresh, "raised to 6 the door is [%i] deep, one made at it [%i]", depth, fresh);
    const VoxelNode* voxels = zox_get(zox_tst_br_model, VoxelNode);
    const VoxelNode* same = zox_get(zox_tst_br_fresh, VoxelNode);
    int solid = 0, differ = 0;
    for (int x = 0; x < 128; x += 3) for (int y = 0; y < 128; y += 3) for (int z = 0; z < 128; z += 3) {
        const byte voxel = getv_VoxelNode(voxels, depth, (byte3) { x, y, z });
        solid += voxel != 0;
        differ += voxel != getv_VoxelNode(same, fresh, (byte3) { x, y, z });
    }
    zox_tst_check(solid && !differ, "[%i] of its voxels (of [%i]) aren't those of one made at 6", differ, solid);
    zox_tst_check(fabsf(zox_tst_br_model_size(world, zox_tst_br_model) - zox_tst_br_size) < 0.0001f, "it's [%f] big, it was [%f]",
        zox_tst_br_model_size(world, zox_tst_br_model), zox_tst_br_size);
    zox_tst_check(zox_valid(zox_tst_br_placed) && zox_tst_br_linked(world) == zox_tst_br_placed, "the placed door isn't the one placed");
    zox_tst_check(zox_getv(zox_tst_br_face, TextureSize).x == 64, "a solid block's face is [%i]", zox_getv(zox_tst_br_face, TextureSize).x);
    zox_tst_br_set(world, zox_tst_br_before);
}
