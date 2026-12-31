// tst: tree_vode, a grown tree (BlockTree) in an all air chunk (air_chunk.c), its trunk's blocks queued as vegetation draws them
//  - up close it's drawn on a skeleton of its own model, its limbs the shared one's; its chunk further off, the shared one's
//    instance, its own deleted
//  - a body sent at its trunk stops there, one sent over where it forks goes through its crown
//  - a block of its trunk broken: all of it goes and it drops the wood of its whole trunk; its chunk deleted, it goes too
//  - run: bash bsh/tst.sh tree_vode
static struct {
    byte stage, height;
    byte3 base;
    entity chunk, tree, item, vode, own, bodies[2];
    zox_tst_clock clock;
} zox_tst_tree;

static int3 zox_tst_tree_place(ecs* world) {
    return int3_add(int3_scale(zox_getv(zox_tst_tree.chunk, ChunkPosition), octree_size(zox_getv(zox_tst_tree.chunk, NodeDepth))),
        byte3_to_int3(zox_tst_tree.base));
}

static void zox_tst_tree_plant(ecs* world) {
    const entity chunk = zox_tst_tree.chunk, models = zox_get_link(world, zox_tst_tree.tree, ModelLink);
    const int3 place = zox_tst_tree_place(world);
    VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
    const byte filler = block_filler_voxel(world, zox_tst_world_realm, zox_tst_tree.tree);
    int3 under = int3_zero, off;
    a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = zox_getv(zox_tst_tree.tree, BlockIndex), .data = 1, .position = zox_tst_tree.base });
    for (int h = 1; grown_tree_trunk(world, models, 16, place, h, &off); h++) {
        a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = filler, .data = block_offset_encode(int3_sub(under, off)),
            .position = int3_to_byte3(int3_add(byte3_to_int3(zox_tst_tree.base), off)) });
        under = off;
    }
    zox_tst_tree.height = grown_tree_height(world, zox_tst_tree.tree, place);
}

static entity zox_tst_tree_body(ecs* world, float height) {
    const entity e = zox_new();
    zox_setv(e, Position3D, zox_tst_air_position(world, zox_tst_tree.chunk, (float3) { 2, zox_tst_tree.base.y + height, zox_tst_tree.base.z }));
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Bounds3D, float3_single(0.2f));
    zox_setv(e, Velocity3D, ((float3) { 4, 0, 0 }));
    zox_setv(e, Acceleration3D, float3_zero);
    zox_setv(e, Gravity3D, float3_zero);
    zox_setv(e, Grounded, 0);
    zox_set_link(world, e, TerrainLink, zox_tst_world_terrain);
    return e;
}

static byte zox_tst_tree_start(ecs* world) {
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    if (!zox_tst_tree.tree) {
        zox_tst_tree.chunk = chunk;
        zox_tst_tree.tree = zox_tst_tree_block(world, zox_tst_world_realm, zox_get(zox_tst_world_realm, BiomeLinks)->value[0]);
        zox_tst_tree.item = zox_new();
        zox_add(zox_tst_tree.item, Item);
        zox_setv(zox_tst_tree.item, Quantity, 1);
        zox_make_prefab(zox_tst_tree.item);
        zox_link(world, zox_tst_tree.tree, ItemLink, zox_tst_tree.item);
        zox_tst_tree.base = (byte3) { 8, 1, 8 };
        return 0;
    }
    zox_tst_waiting = "the trees grown";
    byte grown = 1;
    zox_each_child(world, zox_get_link(world, zox_tst_tree.tree, ModelLink), zox_id(Model), model) {
        grown &= !zox_has(model, Generating);
    }
    if (grown) {
        zox_tst_tree_plant(world);
    }
    return grown;
}

static byte zox_tst_tree_find(ecs* world) {
    const VoxelNode* node = get_VoxelNode(zox_get(zox_tst_tree.chunk, VoxelNode), zox_getv(zox_tst_tree.chunk, NodeDepth), zox_tst_tree.base);
    zox_tst_tree.vode = node && is_linked_VoxelNode(node) ? get_entity_VoxelNode(node) : 0;
    return zox_valid(zox_tst_tree.vode) && zox_is_linked_any(world, zox_tst_tree.vode, ModelLink);
}

static byte zox_tst_tree_unique(ecs* world) {
    if (!zox_tst_tree_find(world)) {
        return 0;
    }
    const entity vode = zox_tst_tree.vode, own = zox_get_link(world, vode, UniqueModelLink);
    if (!zox_valid(own) || zox_get_link(world, vode, ModelLink) != own) {
        return 0;
    }
    const entity shared = block_vox_model(world, zox_get_link(world, zox_tst_tree.tree, ModelLink), zox_tst_tree_place(world));
    const ModelLimbs *limbs = zox_get(own, ModelLimbs), *like = zox_get(shared, ModelLimbs);
    zox_tst_check(zox_valid(zox_get_link(world, vode, SkeletonLink)) && !zox_has(vode, RendererInstance), "up close it isn't on a skeleton");
    const float3 foot = float3_sub(zox_getv(vode, Position3D), (float3) { 0, zox_getv(vode, Bounds3D).y, 0 });
    const float3 bone = zox_getv(zox_get(zox_get_link(world, vode, SkeletonLink), BoneLinks)->value[0], Position3D);
    zox_tst_check(float3_distance(foot, bone) < 0.1f, "it stands at [%.1f %.1f %.1f], its first bone is at [%.1f %.1f %.1f]",
        foot.x, foot.y, foot.z, bone.x, bone.y, bone.z);
    zox_tst_check(zox_getv(own, NodeDepth) == zox_getv(shared, NodeDepth) + 1 && limbs->length == like->length,
        "its own has [%i] limbs, the shared one's [%i]", limbs->length, like->length);
    float apart = 0;
    for (int i = 0; i < limbs->length && i < like->length; i++) {
        apart = fmaxf(apart, float3_length(float3_sub(limbs->value[i].to, float3_scale(like->value[i].to, 2))));
    }
    zox_log("[tst] [%i] limbs, their ends [%f] apart", limbs->length, apart);
    zox_tst_check(apart > 0.1f && apart < 10, "its limbs' ends are [%f] voxels of [64] off the shared one's at most", apart);
    zox_tst_tree.own = own;
    zox_setv(zox_tst_tree.chunk, RenderDistance, vodes_unique_distance);
    return 1;
}

static byte zox_tst_tree_shared(ecs* world) {
    const entity vode = zox_tst_tree.vode;
    if (zox_alive(zox_tst_tree.own) || !zox_has(vode, RendererInstance)) {
        return 0;
    }
    zox_tst_check(!zox_has(vode, SkeletonOwner) && zox_get_link(world, vode, ModelLink) ==
        block_vox_model(world, zox_get_link(world, zox_tst_tree.tree, ModelLink), zox_tst_tree_place(world)), "further off it isn't the shared one's");
    // 16 blocks, 4 halves: as fine as the blocks round it 4 depths past theirs, its finest at most
    const byte round = camera_distance_to_block_depth(zox_getv(zox_tst_tree.chunk, RenderDistance));
    zox_tst_check(zox_getv(vode, RenderDepth) == byte_min(round + 4, zox_getv(zox_get_link(world, vode, ModelLink), MaxRenderDepth)),
        "it's drawn at depth [%i], blocks round it at [%i]", zox_getv(vode, RenderDepth), round);
    zox_tst_tree.bodies[0] = zox_tst_tree_body(world, 2);
    zox_tst_tree.bodies[1] = zox_tst_tree_body(world, zox_tst_tree.height + 1);
    return zox_tst_clock_prepare(&zox_tst_tree.clock, 1 / 60.0);
}

static byte zox_tst_tree_walked(ecs* world) {
    zox_tst_clock_tick(&zox_tst_tree.clock);
    if (zox_tst_tree.clock.time < 1.4) {
        return 0;
    }
    const float trunk = zox_tst_air_position(world, zox_tst_tree.chunk, byte3_to_float3(zox_tst_tree.base)).x;
    const float stopped = zox_getv(zox_tst_tree.bodies[0], Position3D).x, through = zox_getv(zox_tst_tree.bodies[1], Position3D).x;
    zox_tst_check(stopped < trunk && stopped > trunk - 1.5f, "sent at its trunk at [%f] a body is at [%f]", trunk, stopped);
    zox_tst_check(through > trunk + 1, "sent through its crown at [%f] a body is at [%f]", trunk, through);
    int3 off;
    grown_tree_trunk(world, zox_get_link(world, zox_tst_tree.tree, ModelLink), 16, zox_tst_tree_place(world), 2, &off);
    a_VoxelNodeQueue(zox_getm(zox_tst_tree.chunk, VoxelNodeQueue), (VoxelNodeUpdate) {
        .position = int3_to_byte3(int3_add(byte3_to_int3(zox_tst_tree.base), off)) });
    return 1;
}

static byte zox_tst_tree_broken(ecs* world) {
    const byte depth = zox_getv(zox_tst_tree.chunk, NodeDepth), length = octree_size(depth);
    int left = 0, wood = 0, drops = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        left += chunk_voxel(chunk_voxels_of(world, zox_tst_tree.chunk), depth, (byte3) { x, y, z }) != 0;
    }
    zox_each_begin(Pickup);
        if (zox_get_link(world, e, ItemLink) == zox_tst_tree.item) {
            wood += zox_getv(e, Quantity);
            drops++;
        }
    zox_each_end();
    if (left || !drops || zox_alive(zox_tst_tree.vode)) {
        return 0;
    }
    zox_tst_check(!left && !zox_alive(zox_tst_tree.vode), "a block of its trunk broken, [%i] of it are left", left);
    zox_tst_check(drops == 1 && wood == zox_tst_tree.height, "it dropped [%i] wood in [%i], its trunk was [%i]", wood, drops, zox_tst_tree.height);
    zox_tst_tree_plant(world);
    return 1;
}

static byte zox_tst_tree_leaves(ecs* world) {
    if (!zox_tst_tree_find(world)) {
        return 0;
    }
    zox_delete(zox_tst_tree.chunk);
    return 1;
}

static byte zox_tst_tree_gone(ecs* world) {
    (void) world;
    return !zox_alive(zox_tst_tree.vode);
}

static byte zox_tst_tree_vode_ready(ecs* world) {
    static const struct { const char* waits; byte (*step)(ecs*); } steps[] = {
        { "the chunk", zox_tst_tree_start }, { "up close, its own on a skeleton", zox_tst_tree_unique },
        { "further off, the shared one", zox_tst_tree_shared }, { "the bodies on their way", zox_tst_tree_walked },
        { "all of it gone", zox_tst_tree_broken }, { "it planted again", zox_tst_tree_leaves }, { "it gone with its chunk", zox_tst_tree_gone } };
    zox_tst_waiting = steps[zox_tst_tree.stage].waits;
    zox_tst_progress(zox_tst_tree.stage);
    if (steps[zox_tst_tree.stage].step(world)) {
        zox_tst_tree.stage++;
    }
    return zox_tst_tree.stage == sizeof(steps) / sizeof(*steps);
}

static void zox_tst_tree_vode_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_tree.stage == 7, "it stopped at stage [%i]", zox_tst_tree.stage);
}

void zox_tsts_tree_vode(ecs* world) {
    (void) world;
    zox_tst_add("tree_vode", zox_tst_tree_vode_ready, zox_tst_tree_vode_check, 20);
}
