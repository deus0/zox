// parts cut out of a body that's grown whole: grown once for all of them, each then its own model with its corner at 0 (ModelCut says where that was). Each
//  is one entity's work, so they're cut side by side on the workers
//  - the same voxels as the part grown by itself (ModelPart on a model with a graph: tst flesh_part)
#define cut_block_depth 5               // a body is looked through so many levels of a tree at a time, not all of it

typedef struct {
    byte* voxels;
    byte* bones;
} CutBlock;

// nothing where the block is past the end of the tree, as it is for a part at the edge of its body's cube
static void cut_fill(const VoxelNode* voxels, const BoneNode* bones, byte depth, int3 low, int side, CutBlock* to) {
    const int3 origin = { -low.x, -low.y, -low.z };
    memset(to->voxels, 0, side * side * side);
    memset(to->bones, 0, side * side * side);
    octree_fill_grid(*voxels, 0, depth, int3_zero, origin, to->voxels, side, 0);
    octree_fill_grid(*bones, 0, depth, int3_zero, origin, to->bones, side, 0);
}

// only what's of the part stays, its box in the whole grown round it
static int cut_keep(const BodyParts* parts, int part, int3 low, int side, CutBlock* from, int3* least, int3* most) {
    int kept = 0, i = 0;
    for (int x = 0; x < side; x++) for (int y = 0; y < side; y++) for (int z = 0; z < side; z++, i++) {
        const int3 at = { low.x + x, low.y + y, low.z + z };
        if (!from->voxels[i] || !from->bones[i] || body_part_at(parts, from->bones[i] - 1, (float3) { at.x + 0.5f, at.y + 0.5f, at.z + 0.5f }) != part) {
            from->voxels[i] = from->bones[i] = 0;
            continue;
        }
        *least = int3_min_each(*least, at);
        *most = int3_max_each(*most, at);
        kept++;
    }
    return kept;
}

// the part's voxels into its own tree, less deep than its body's and its voxels as big; 0 it has none or is too big for it
static byte cut_part(const ModelLimbs* limbs, byte2 of, const VoxelNode* voxels, const BoneNode* bones, byte depth, VoxelNode* own, byte own_depth, int3* size, ModelCut* cut) {
    BodyParts parts = create_body_parts(limbs);
    const int part = body_part_find(&parts, of), side = octree_size(int_min(depth, cut_block_depth)), all = octree_size(depth);
    CutBlock block = { malloc(side * side * side), malloc(side * side * side) };
    int3 least = int3_single(all), most = int3_single(-1);
    for (int x = 0; x < all && part >= 0; x += side) for (int y = 0; y < all; y += side) for (int z = 0; z < all; z += side) {
        cut_fill(voxels, bones, depth, (int3) { x, y, z }, side, &block);
        cut_keep(&parts, part, (int3) { x, y, z }, side, &block, &least, &most);
    }
    free(block.voxels);
    free(block.bones);
    const int longest = int_max(most.x - least.x, int_max(most.y - least.y, most.z - least.z)) + 1;
    const byte fits = most.x >= 0 && longest <= octree_size(own_depth);
    if (fits) {
        *size = int3_add(int3_sub(most, least), int3_one);
        byte deep = 0;
        while (octree_size(deep) < longest) {
            deep++;
        }
        const int length = octree_size(deep);
        block = (CutBlock) { malloc(length * length * length), malloc(length * length * length) };
        cut_fill(voxels, bones, depth, least, length, &block);
        cut_keep(&parts, part, least, length, &block, &least, &most);
        octree_put(own, own_depth - deep, int3_zero, octree_from_grid(0, deep, int3_zero, block.voxels, length, *size));
        free(block.voxels);
        free(block.bones);
        *cut = (ModelCut) { int3_to_ushort3(least), parts.joints[part].at };
    }
    dispose_body_parts(&parts);
    return fits;
}

// a model made its part of a grown body, that one's only read and its own only written, each under its own lock
static ModelCut model_cut(ecs* world, entity model, entity whole, byte2 part, byte depth, VoxelNode* own, ColorRGBs* colors, int3* size) {
    ModelCut cut = { ushort3_zero, float3_zero };
    if (!zox_valid(whole) || !zox_has(whole, ModelLimbs) || !zox_has(whole, BoneNode)) {
        zox_loge("[model_cut] [%s] has no grown body", zox_getn(model));
        return cut;
    }
    spinlock* locks[] = { zox_octree_lock(world, whole) };
    VoxelNode made = octree_leaf(0);
    zox_octree_locks_read_begin(locks, 1);
    const byte any = cut_part(zox_get(whole, ModelLimbs), part, zox_get(whole, VoxelNode), zox_get(whole, BoneNode), zox_getv(whole, NodeDepth), &made, depth, size, &cut);
    zox_octree_locks_read_end(locks, 1);
    if (!any) {
        zox_loge("[model_cut] [%s] has no part [%i] side [%i] that fits its model", zox_getn(whole), part.x, part.y);
    }
    spinlock* lock = zox_octree_lock(world, model);
    zox_octree_lock_begin(lock);
    collapse_VoxelNode(own);
    *own = made;
    const ColorRGBs* from = zox_get(whole, ColorRGBs);
    resize_ColorRGBs(colors, from->length);
    memcpy(colors->value, from->value, from->length * sizeof(color_rgb));
    zox_octree_lock_end(lock);
    return cut;
}

void model_cut_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ModelPart);
    zox_sys_in(NodeDepth);
    zox_sys_out(VoxelNode);
    zox_sys_out(ColorRGBs);
    zox_sys_out(ChunkSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ModelPart, part);
        zox_sys_i(NodeDepth, depth);
        zox_sys_o(VoxelNode, own);
        zox_sys_o(ColorRGBs, colors);
        zox_sys_o(ChunkSize, size);
        const entity whole = zox_get_link(world, e, ModelWholeLink);
        if (zox_valid(whole) && zox_has(whole, Generating)) {
            continue;
        }
        const ModelCut cut = model_cut(world, e, whole, part->value, depth->value, own, colors, &size->value);
        zox_set_ptr(e, ModelCut, cut);
        zox_remove(e, CutModel);
        zox_add(e, VoxelNodeDirty);
        zox_remove(e, Generating);
    }
    zox_sys_on_end();
} zoxd_system(model_cut_system);

// a model to be one part of a whole body, grown or still growing (of a bone and side: ModelPart)
void model_cut_from(ecs* world, entity model, entity whole, byte2 part) {
    zox_setv(model, ModelPart, part);
    zox_link(world, model, ModelWholeLink, whole);
    zox_add(model, CutModel);
    zox_add(model, Generating);
}

static void zox_systems_flesh(ecs* world) {
    // a prefab's too: a realm part's model
    zox_system(
        model_cut_system,
        zoxp_update,
        [in] flesh_models.ModelPart,
        [in] chunks.NodeDepth,
        [out] chunks3.VoxelNode,
        [out] colorz.ColorRGBs,
        [out] chunks3.ChunkSize,
        [none] flesh_models.CutModel,
        [none] ?Prefab,
    );
}
