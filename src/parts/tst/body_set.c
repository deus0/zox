// tst: body_set, a small body grown whole and cut into its parts (ins/body_set.c), then a character of a kind that has it (BodySetLink)
//  - each of its 17 parts has voxels of its own and an icon with pixels
//  - put together on the character it's the whole again: no voxel where the whole has none, and few left out (where an arm only touches the trunk
//    one is, so it can lift: sys/combine.c combine_part_touches)
//  - no game: the graph's a few lines here, the character bare in the void (zox_tst_body_ready)
//  - run: bash bsh/tst.sh body_set
static entity zox_tst_bset = 0;

static byte zox_tst_bset_part_done(ecs* world, entity item) {
    const entity model = zox_get_link(world, item, ModelLink), texture = zox_get_link(world, item, TextureLink);
    return zox_valid(model) && !zox_has(model, Generating) && zox_valid(texture) && zox_has(texture, TextureData) &&
        zox_get(texture, TextureData)->length && !texture_generating(world, texture);
}

static byte zox_tst_body_set_ready(ecs* world) {
    if (!zox_tst_world_ready(world)) {
        return 0;
    }
    if (!zox_tst_bset) {
        zox_tst_bset = spawn_body_set(world, zox_tst_world_realm, "small", zox_tst_head_graph(world, "small", 7, zox_tst_body_lines, "soft=0.2 even=1"), 1);
        zox_set_link(world, prefab_character3_skeleton, BodySetLink, zox_tst_bset);
        return 0;
    }
    zox_tst_waiting = "its parts cut and their icons";
    entity_array_d* items = zox_children_collect(world, zox_tst_bset, zox_id(BodyPart));
    byte done = items->size > 0;
    for (size_t i = 0; i < items->size; i++) {
        done &= zox_tst_bset_part_done(world, items->data[i]);
    }
    dispose_entity_array_d(items);
    const entity character = done ? zox_tst_body_ready(world, 0, (float3) { 0, 1000, 0 }) : 0;
    if (!character) {
        return 0;
    }
    zox_tst_waiting = "its body put together";
    const entity vox = get_skeleton_vox(world, zox_get_link(world, character, SkeletonLink));
    return zox_getv(character, BodyDirty) == zox_generate_body_end && zox_valid(vox) && !zox_has(vox, CombineVox) && octree_is_open(*zox_get(vox, VoxelNode));
}

// a model's voxels in a grid from its lowest corner, how many
static int zox_tst_bset_grid(ecs* world, entity model, byte* grid, int side) {
    const byte depth = zox_getv(model, NodeDepth);
    byte* all = malloc(side * side * side);
    octree_fill_grid(*zox_get(model, VoxelNode), 0, depth, int3_zero, int3_zero, all, side, 0);
    int3 low = int3_single(side);
    for (int i = 0; i < side * side * side; i++) {
        low = all[i] ? (int3) { int_min(low.x, i / (side * side)), int_min(low.y, i / side % side), int_min(low.z, i % side) } : low;
    }
    memset(grid, 0, side * side * side);
    int count = 0;
    for (int x = low.x; x < side; x++) for (int y = low.y; y < side; y++) for (int z = low.z; z < side; z++) {
        const byte filled = all[(x * side + y) * side + z] != 0;
        grid[((x - low.x) * side + y - low.y) * side + z - low.z] = filled;
        count += filled;
    }
    free(all);
    return count;
}

static void zox_tst_body_set_check(ecs* world) {
    entity_array_d* items = zox_children_collect(world, zox_tst_bset, zox_id(BodyPart));
    int empty = 0, bare = 0;
    for (size_t i = 0; i < items->size; i++) {
        const VoxelNode* voxels = zox_get(zox_get_link(world, items->data[i], ModelLink), VoxelNode);
        const TextureData* icon = zox_get(zox_get_link(world, items->data[i], TextureLink), TextureData);
        int pixels = 0;
        for (int j = 0; j < icon->length; j++) {
            pixels += icon->value[j].a != 0;
        }
        empty += !octree_is_open(*voxels) && !octree_value(*voxels);
        bare += !pixels;
    }
    zox_tst_check(items->size == 17, "it has [%zu] parts, not 17", items->size);
    zox_tst_check(!empty && !bare, "[%i] parts have no voxels and [%i] no picture", empty, bare);
    dispose_entity_array_d(items);
    entity_array_d* models = zox_children_collect(world, zox_tst_bset, zox_id(ModelLimbs));
    const entity vox = get_skeleton_vox(world, zox_get_link(world, zox_tst_body, SkeletonLink));
    const int side = octree_size(body_whole_depth()), all = side * side * side;
    zox_tst_check(models->size == 1, "[%zu] whole bodies in the set", models->size);
    byte* whole = malloc(all);
    byte* body = malloc(all);
    const int filled = zox_tst_bset_grid(world, models->data[0], whole, side), joined = zox_tst_bset_grid(world, vox, body, side);
    int extra = 0;
    for (int i = 0; i < all; i++) {
        extra += body[i] && !whole[i];
    }
    zox_log("[tst] the whole has [%i] voxels, its parts put together [%i]", filled, joined);
    zox_tst_check(!extra, "[%i] voxels of the body are where the whole has none", extra);
    zox_tst_check(joined > filled * 0.98f, "put together it has [%i] voxels of [%i]", joined, filled);
    free(whole);
    free(body);
    dispose_entity_array_d(models);
}
