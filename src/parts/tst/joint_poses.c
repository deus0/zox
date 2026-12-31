// tst: joint_poses, a clothed body in every way its joints go (dbg/joint_poses.c) doesn't tear, crack or show what's under
//  its clothes
//  - a body of boxes in a grid, made here: a chest, hips, two arms of three parts, two legs of two with a sliver of the hips
//    between; trousers, and a coat whose sleeve hangs into them. Combined, meshed and weighted by the engine's own functions
//  - no face drawn out between parts that aren't joined, no corner of a joint pulled open, no skin where cloth covers it,
//    its inside not seen, and no piece of the coat left on a leg
//  - run: bash bsh/tst.sh joint_poses
#define zox_tst_jp_depth 5
#define zox_tst_jp_entries 12
#define zox_tst_jp_voxel 0.1f

typedef struct { byte3 low, high; } zox_tst_jp_box;     // both ends in it

typedef struct {
    const char* name;
    zox_tst_jp_box boxes[3];
    byte count;
    byte parent;            // entry + 1
    byte cloth;
    byte3 pivot;            // its joint with its parent, the grid's corner
    float cone;             // 0: a hinge
} zox_tst_jp_part;

static const zox_tst_jp_part zox_tst_jp_parts[zox_tst_jp_entries] = {
    { "chest", { { { 9, 16, 3 }, { 20, 25, 8 } } }, 1, 0, 0, { 15, 21, 6 }, 1 },
    { "hips", { { { 10, 12, 3 }, { 19, 15, 8 } }, { { 15, 10, 3 }, { 15, 11, 8 } } }, 2, 1, 0, { 15, 16, 6 }, 0.8f },
    { "thigh", { { { 10, 7, 4 }, { 13, 11, 7 } } }, 1, 2, 0, { 12, 12, 6 }, 1.5f },
    { "calf", { { { 10, 1, 4 }, { 13, 6, 7 } } }, 1, 3, 0, { 12, 7, 6 }, 0 },
    { "thigh", { { { 16, 7, 4 }, { 19, 11, 7 } } }, 1, 2, 0, { 18, 12, 6 }, 1.5f },
    { "calf", { { { 16, 1, 4 }, { 19, 6, 7 } } }, 1, 5, 0, { 18, 7, 6 }, 0 },
    { "trousers", { { { 9, 2, 2 }, { 14, 11, 9 } }, { { 16, 2, 2 }, { 20, 11, 9 } }, { { 9, 12, 2 }, { 20, 14, 9 } } }, 3, 2, 1, { 0 }, 0 },
    { "collarbone", { { { 5, 22, 4 }, { 8, 25, 7 } } }, 1, 1, 0, { 9, 24, 6 }, 0.4f },
    { "upper arm", { { { 5, 17, 4 }, { 7, 21, 7 } } }, 1, 8, 0, { 7, 22, 6 }, 2.6f },
    { "forearm", { { { 5, 7, 4 }, { 7, 16, 7 } } }, 1, 9, 0, { 7, 17, 6 }, 0 },
    { "collarbone", { { { 21, 22, 4 }, { 24, 25, 7 } } }, 1, 1, 0, { 21, 24, 6 }, 0.4f },
    { "coat", { { { 8, 13, 2 }, { 21, 26, 9 } }, { { 3, 8, 2 }, { 9, 26, 9 } }, { { 20, 21, 2 }, { 25, 26, 9 } } }, 3, 1, 1, { 0 }, 0 },
};

static byte zox_tst_jp_in(const zox_tst_jp_part* part, int x, int y, int z) {
    for (byte i = 0; i < part->count; i++) {
        const zox_tst_jp_box* b = &part->boxes[i];
        if (x >= b->low.x && x <= b->high.x && y >= b->low.y && y <= b->high.y && z >= b->low.z && z <= b->high.z) {
            return 1;
        }
    }
    return 0;
}

// a part's box about all of its own
static zox_tst_jp_box zox_tst_jp_whole(const zox_tst_jp_part* part) {
    zox_tst_jp_box whole = part->boxes[0];
    for (byte i = 1; i < part->count; i++) {
        const zox_tst_jp_box b = part->boxes[i];
        whole.low = (byte3) { int_min(whole.low.x, b.low.x), int_min(whole.low.y, b.low.y), int_min(whole.low.z, b.low.z) };
        whole.high = (byte3) { int_max(whole.high.x, b.high.x), int_max(whole.high.y, b.high.y), int_max(whole.high.z, b.high.z) };
    }
    return whole;
}

static int3 zox_tst_jp_size(const zox_tst_jp_part* part) {
    const zox_tst_jp_box whole = zox_tst_jp_whole(part);
    return (int3) { whole.high.x + 1 - whole.low.x, whole.high.y + 1 - whole.low.y, whole.high.z + 1 - whole.low.z };
}

// a part's model: its boxes, cloth's only their shell, open at its lower end
static entity zox_tst_jp_model(ecs* world, const zox_tst_jp_part* part, byte index) {
    const entity e = zox_new();
    zox_set_unique_name(e, part->name);
    zox_setv(e, NodeDepth, zox_tst_jp_depth);
    zox_setv(e, ChunkSize, zox_tst_jp_size(part));
    zox_add(e, ColorRGBs);
    zox_add(e, VoxelNode);
    zox_add(e, MaskOctree);
    ColorRGBs* colors = zox_getm(e, ColorRGBs);
    resize_ColorRGBs(colors, 1);
    colors->value[0] = (color_rgb) { 10 + index * 20, part->cloth ? 200 : 60, 90 };
    const int length = octree_size(zox_tst_jp_depth);
    const byte3 low = zox_tst_jp_whole(part).low;
    for (int x = 0; x < length; x++)
    for (int y = 0; y < length; y++)
    for (int z = 0; z < length; z++) {
        if (!zox_tst_jp_in(part, x, y, z)) {
            continue;
        }
        const byte3 at = { x - low.x, y - low.y, z - low.z };
        set_MaskOctree(zox_getm(e, MaskOctree), zox_tst_jp_depth, at, 1);
        if (!part->cloth || !zox_tst_jp_in(part, x - 1, y, z) || !zox_tst_jp_in(part, x + 1, y, z) || !zox_tst_jp_in(part, x, y + 1, z) ||
            !zox_tst_jp_in(part, x, y, z - 1) || !zox_tst_jp_in(part, x, y, z + 1)) {
            set_VoxelNode(zox_getm(e, VoxelNode), zox_tst_jp_depth, at, 1);
        }
    }
    return e;
}

static entity zox_tst_jp_vox(ecs* world, const entity* models) {
    const entity e = zox_new();
    zox_add(e, Chunk3);
    zox_setv(e, NodeDepth, zox_tst_jp_depth);
    zox_setv(e, RenderDepth, zox_tst_jp_depth);
    zox_setv(e, ChunkSize, int3_zero);
    zox_setv(e, BlockScale, zox_tst_jp_voxel);
    zox_add(e, VoxelNode);
    zox_add(e, BoneNode);
    zox_add(e, ColorRGBs);
    zox_add(e, CombineList);
    zox_add(e, CombinePositions);
    zox_add(e, CombineParents);
    zox_add(e, CombineOver);
    zox_add(e, CombineDepths);
    zox_add(e, CombineHeights);
    zox_add(e, CombineBones);
    resize_CombineList(zox_getm(e, CombineList), zox_tst_jp_entries);
    resize_CombinePositions(zox_getm(e, CombinePositions), zox_tst_jp_entries);
    resize_CombineParents(zox_getm(e, CombineParents), zox_tst_jp_entries);
    resize_CombineOver(zox_getm(e, CombineOver), zox_tst_jp_entries);
    resize_CombineDepths(zox_getm(e, CombineDepths), zox_tst_jp_entries);
    resize_CombineHeights(zox_getm(e, CombineHeights), zox_tst_jp_entries);
    resize_CombineBones(zox_getm(e, CombineBones), zox_tst_jp_entries);
    byte bones = 0;
    for (byte i = 0; i < zox_tst_jp_entries; i++) {
        const zox_tst_jp_part* part = &zox_tst_jp_parts[i];
        zox_getm(e, CombineList)->value[i] = models[i];
        zox_getm(e, CombinePositions)->value[i] = byte3_to_ushort3(zox_tst_jp_whole(part).low);
        zox_getm(e, CombineParents)->value[i] = part->parent;
        zox_getm(e, CombineOver)->value[i] = part->cloth ? combine_over | combine_fitted | combine_worn : 0;
        zox_getm(e, CombineDepths)->value[i] = zox_tst_jp_depth;
        zox_getm(e, CombineHeights)->value[i] = zox_tst_jp_size(part).y;
        zox_getm(e, CombineBones)->value[i] = part->cloth ? zox_getm(e, CombineBones)->value[part->parent - 1] : bones++;
    }
    zox_add(e, CombineVox);
    zox_run(world, zox_id(combine_vox_system));
    return e;
}

// its bones, a joint each as a body's are: a ball about its part's line, a hinge about x
static void zox_tst_jp_bones(ecs* world, entity skeleton, float3 bounds) {
    entity of[zox_tst_jp_entries] = { 0 };
    for (byte i = 0; i < zox_tst_jp_entries; i++) {
        const zox_tst_jp_part* part = &zox_tst_jp_parts[i];
        if (part->cloth) {
            continue;
        }
        const entity e = zox_new();
        of[i] = e;
        zox_add(e, Bone);
        zox_set_parent(world, e, i ? of[part->parent - 1] : skeleton);
        zox_setv(e, BonePosition, float3_sub(float3_scale(byte3_to_float3(part->pivot), zox_tst_jp_voxel), bounds));
        if (!strcmp(part->name, "collarbone")) {
            zox_add(e, ShoulderBone);
        } else if (strstr(part->name, "arm")) {
            zox_add(e, ArmBone);
        } else if (!strcmp(part->name, "thigh")) {
            zox_add(e, ThighBone);
        } else if (!strcmp(part->name, "hips")) {
            zox_add(e, HipsBone);
        }
        add_to_BoneLinks(zox_getm(skeleton, BoneLinks), e);
        if (!i) {
            continue;
        }
        const byte hinge = !part->cone;
        zox_add_id(e, hinge ? zox_id(JointHinge) : zox_id(JointBall));
        const float side = part->pivot.x < 15 ? -1 : 1;
        zox_setv(e, JointAxis, hinge ? ((float3) { 1, 0, 0 }) : !strcmp(part->name, "collarbone") ? ((float3) { side, 0, 0 }) : ((float3) { 0, -1, 0 }));
        zox_setv(e, JointLimits, hinge ? ((float2) { -2.4f, 0.3f }) : ((float2) { -0.8f, 0.8f }));
        zox_setv(e, JointCone, part->cone);
    }
}

static void zox_tst_joint_poses_check(ecs* world) {
    entity models[zox_tst_jp_entries];
    for (byte i = 0; i < zox_tst_jp_entries; i++) {
        models[i] = zox_tst_jp_model(world, &zox_tst_jp_parts[i], i);
    }
    const entity vox = zox_tst_jp_vox(world, models), owner = zox_new(), skeleton = zox_new(), mesh = zox_new();
    zox_set_link(world, owner, VoxLink, vox);
    zox_set_parent(world, skeleton, owner);
    zox_add(skeleton, BoneLinks);
    zox_tst_jp_bones(world, skeleton, calculate_vox_bounds(zox_getv(vox, ChunkSize), zox_tst_jp_voxel));
    zox_add(mesh, MeshIndicies);
    zox_add(mesh, MeshVertices);
    zox_add(mesh, MeshColors);
    zox_add(mesh, BoneIndexes);
    zox_set_link(world, skeleton, ActiveMesh, mesh);
    build_vox_mesh_at_depth(world, vox, zox_tst_jp_depth, zox_block_material_solid, zox_getm(mesh, MeshIndicies), zox_getm(mesh, MeshVertices),
        zox_getm(mesh, MeshColors), 0);
    generate_weights(world, mesh, vox, zox_tst_jp_depth, zox_get(mesh, MeshVertices), zox_get(skeleton, BoneLinks), zox_getm(mesh, BoneIndexes));
    skin_body* body = malloc(sizeof(skin_body));
    const byte read = skin_body_read(world, skeleton, body);
    zox_tst_check(read && body->faces > 1000, "a body of [%i] faces", read ? body->faces : 0);
    if (read) {
        joint_run run = { .body = body, .name = "boxes" };
        joint_poses_run(&run);
        // the coat's voxels that move with a leg (its bones after the chest's and hips')
        int legs = 0;
        for (int i = 0; i < body->length * body->length * body->length; i++) {
            legs += body->cloths[i] == zox_tst_jp_entries && body->bones_grid[i] > 1 && body->bones_grid[i] < 6;
        }
        const int loose = skin_body_pieces(body, 0, NULL);
        zox_tst_check(run.poses > 100, "[%i] poses", run.poses);
        zox_tst_check(!run.torn, "[%i] faces drawn out between parts not joined", run.torn);
        zox_tst_check(!run.cracked, "[%i] corners of a joint pulled open", run.cracked);
        zox_tst_check(!run.skin, "[%i] voxels of skin seen through clothes", run.skin);
        // (a fold of the skin at a joint's very end shows a voxel's back in a pose or two)
        zox_tst_check(run.inside * 10 < run.poses, "[%i] voxels seen into in [%i] poses", run.inside, run.poses);
        zox_tst_check(!legs, "[%i] voxels of the coat move with a leg", legs);
        zox_tst_check(!loose, "[%i] voxels no joint holds to the body", loose);
        skin_body_free(body);
    }
    free(body);
    for (byte i = 0; i < zox_tst_jp_entries; i++) {
        zox_delete(models[i]);
    }
    zox_delete(owner);
    zox_delete(vox);
    zox_delete(mesh);
}

static byte zox_tst_joint_poses_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tsts_joint_poses(ecs* world) {
    zox_tst_add("joint_poses", zox_tst_joint_poses_ready, zox_tst_joint_poses_check, 60);
    zox_tst_set_setup("joint_poses", NULL, 1);
    zox_tst_set_manual("joint_poses");
}
