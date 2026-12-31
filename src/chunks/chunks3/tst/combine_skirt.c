// tst: combine_skirt, clothes round two legs: a pair of legs' (shorts) leave a gap between the legs, a skirt (combine_skirt)
//  is closed across it, moved there by the hips
//  - and where cloth is left out the leg under it is its colour, no skin bared
//  - hips over two legs a voxel apart, a sheet of cloth before them all, over the hips
//  - run: bash bsh/tst.sh combine_skirt
#define zox_tst_skirt_depth 3
#define zox_tst_skirt_length 8

// inside: how far back its volume (MaskOctree) goes, clothes' round what they cover
static entity zox_tst_skirt_box(ecs* world, byte3 low, byte3 high, byte inside, color_rgb colour) {
    const entity e = zox_new();
    zox_setv(e, NodeDepth, zox_tst_skirt_depth);
    zox_setv(e, ChunkSize, int3_single(zox_tst_skirt_length));
    zox_add(e, ColorRGBs);
    zox_add(e, VoxelNode);
    zox_add(e, MaskOctree);
    ColorRGBs* colors = zox_getm(e, ColorRGBs);
    resize_ColorRGBs(colors, 1);
    colors->value[0] = colour;
    byte3 p;
    for (p.x = low.x; p.x <= high.x; p.x++)
    for (p.y = low.y; p.y <= high.y; p.y++)
    for (p.z = inside; p.z <= high.z; p.z++) {
        if (p.z >= low.z) {
            set_chunk_voxel(chunk_voxels_of(world, e), zox_tst_skirt_depth, p, 1, 0);
        }
        set_MaskOctree(zox_getm(e, MaskOctree), zox_tst_skirt_depth, p, 1);
    }
    return e;
}

#define zox_tst_skirt_cloth ((color_rgb) { 50, 100, 200 })

// how much of the cloth's lowest row is there; hips: how many of those move with the hips; bare: how much of the legs shows
//  its skin through what isn't
static byte zox_tst_skirt_row(ecs* world, const entity* parts, byte flags, byte* hips, byte* bare) {
    const entity e = zox_new();
    zox_add(e, Chunk3);
    zox_setv(e, NodeDepth, zox_tst_skirt_depth);
    zox_setv(e, RenderDepth, 0);
    zox_setv(e, ChunkSize, int3_zero);
    zox_add(e, VoxelNode);
    zox_add(e, BoneNode);
    zox_add(e, ColorRGBs);
    zox_add(e, CombineList);
    zox_add(e, CombinePositions);
    zox_add(e, CombineParents);
    zox_add(e, CombineOver);
    const byte parents[] = { 0, 1, 1, 1 };
    CombineList* voxes = zox_getm(e, CombineList);
    CombinePositions* positions = zox_getm(e, CombinePositions);
    CombineParents* joined = zox_getm(e, CombineParents);
    CombineOver* over = zox_getm(e, CombineOver);
    resize_CombineList(voxes, 4);
    resize_CombinePositions(positions, 4);
    resize_CombineParents(joined, 4);
    resize_CombineOver(over, 4);
    for (byte i = 0; i < 4; i++) {
        voxes->value[i] = parts[i];
        positions->value[i] = byte3_zero;
        joined->value[i] = parents[i];
        over->value[i] = i == 3 ? combine_over | combine_fitted | flags : 0;
    }
    zox_add(e, CombineVox);
    zox_run(world, zox_id(combine_vox_system));
    byte there = 0;
    for (byte x = 0; x < 7; x++) {
        const byte3 at = { x, 0, 4 };
        const VoxelNode* voxel = get_VoxelNode(zox_get(e, VoxelNode), zox_tst_skirt_depth, at);
        const BoneNode* part = get_BoneNode(zox_get(e, BoneNode), zox_tst_skirt_depth, at);
        there += voxel && voxel->value;
        const byte3 under = { x, 0, 3 };
        const VoxelNode* leg = get_VoxelNode(zox_get(e, VoxelNode), zox_tst_skirt_depth, under);
        if (leg && leg->value && !(voxel && voxel->value)) {
            *bare += !color_rgb_equals(zox_get(e, ColorRGBs)->value[leg->value - 1], zox_tst_skirt_cloth);
        }
        *hips += voxel && voxel->value && part && part->value == 1;
    }
    zox_delete(e);
    return there;
}

static void zox_tst_combine_skirt_check(ecs* world) {
    const color_rgb skin = { 200, 100, 50 };
    const entity parts[] = {
        zox_tst_skirt_box(world, (byte3) { 0, 5, 1 }, (byte3) { 6, 7, 3 }, 1, skin),     // hips
        zox_tst_skirt_box(world, (byte3) { 0, 0, 1 }, (byte3) { 2, 4, 3 }, 1, skin),     // legs
        zox_tst_skirt_box(world, (byte3) { 4, 0, 1 }, (byte3) { 6, 4, 3 }, 1, skin),
        zox_tst_skirt_box(world, (byte3) { 0, 0, 4 }, (byte3) { 6, 7, 4 }, 1, zox_tst_skirt_cloth) };
    byte hips = 0, bare = 0;
    const byte shorts = zox_tst_skirt_row(world, parts, 0, &hips, &bare);
    zox_tst_check(shorts > 0 && shorts < 7 && !hips, "shorts have [%i] of 7 across the legs, [%i] the hips'", shorts, hips);
    zox_tst_check(!bare, "[%i] of the legs' skin shows where cloth is left out", bare);
    hips = 0;
    const byte skirt = zox_tst_skirt_row(world, parts, combine_skirt, &hips, &bare);
    zox_tst_check(skirt == 7, "a skirt has [%i] of 7 across the legs", skirt);
    zox_tst_check(hips > 0 && hips < 4, "[%i] of a skirt's 7 move with the hips", hips);
    for (byte i = 0; i < 4; i++) {
        zox_delete(parts[i]);
    }
}
