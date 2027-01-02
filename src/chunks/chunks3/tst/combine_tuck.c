// tst: combine_tuck, shorts that stand out past the shirt worn over them are tucked in there, on either side, and show nowhere through it. Under the shirt
//  they're as they were
//  - hips two wide and tall, a chest and a leg on them, each in a box that's off to one side. Shorts round them two thick and a shirt over those one thick,
//    made round those parts (combine_fit): one side of the shorts first the chest's, then the leg's, that the shirt's chest isn't joined to
//  - and open down its front the shirt leaves what of the shorts shows there, though it's as far out as the shirt beside it
//  - run: bash bsh/tst.sh combine_tuck
#define zox_tst_tuck_parts 3
static const ushort3 zox_tst_tuck_places[zox_tst_tuck_parts] = { { 3, 0, 0 }, { 0, 0, 0 }, { 1, 0, 0 } };

// a cloth made round the parts: part's, from x on other's
static entity zox_tst_tuck_cloth(ecs* world, const entity* parts, byte3 low, byte3 high, byte part, byte x, byte other, color_rgb colour) {
    const entity e = zox_tst_skirt_box(world, low, high, low.z, colour);
    zox_add(e, BoneNode);
    zox_add(e, CombineList);
    zox_add(e, CombinePositions);
    for (byte i = 0; i < zox_tst_tuck_parts; i++) {
        add_to_CombineList(zox_getm(e, CombineList), parts[i]);
        add_to_CombinePositions(zox_getm(e, CombinePositions), zox_tst_tuck_places[i]);
    }
    byte3 p;
    for (p.x = low.x; p.x <= high.x; p.x++) for (p.y = low.y; p.y <= high.y; p.y++) for (p.z = low.z; p.z <= high.z; p.z++) {
        set_BoneNode(zox_getm(e, BoneNode), zox_tst_skirt_depth, p, p.x < x ? part : other);
    }
    return e;
}

static void zox_tst_tuck_body(ecs* world, byte leg, byte open) {
    const color_rgb skin = { 200, 100, 50 };
    entity voxes[5] = { zox_tst_skirt_box(world, (byte3) { 0, 0, 3 }, (byte3) { 0, 0, 4 }, 3, skin), zox_tst_skirt_box(world, (byte3) { 3, 1, 3 }, (byte3) { 4, 7, 4 }, 3, skin),
        zox_tst_skirt_box(world, (byte3) { 3, 0, 3 }, (byte3) { 3, 0, 4 }, 3, skin) };
    voxes[3] = zox_tst_tuck_cloth(world, voxes, (byte3) { 1, 0, 1 }, (byte3) { 6, 5, 6 }, 2, leg ? 5 : 6, leg ? 3 : 1, (color_rgb) { 50, 200, 100 });
    voxes[4] = zox_tst_tuck_cloth(world, voxes, (byte3) { 2, 3, 2 }, (byte3) { 5, 7, 5 }, leg ? 1 : 2, 8, 0, zox_tst_skirt_cloth);
    byte3 p;
    for (p.x = 4; p.x < 6 && open; p.x++) for (p.y = 3; p.y < 8; p.y++) for (p.z = 0; p.z < 3; p.z++) {
        set_VoxelNode(zox_getm(voxes[4], VoxelNode), zox_tst_skirt_depth, p, 0);
        set_BoneNode(zox_getm(voxes[4], BoneNode), zox_tst_skirt_depth, p, 0);
    }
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
    for (byte i = 0; i < 5; i++) {
        add_to_CombineList(zox_getm(e, CombineList), voxes[i]);
        add_to_CombinePositions(zox_getm(e, CombinePositions), i < zox_tst_tuck_parts ? zox_tst_tuck_places[i] : ushort3_zero);
        add_to_CombineParents(zox_getm(e, CombineParents), i < zox_tst_tuck_parts ? i : 1);
        add_to_CombineOver(zox_getm(e, CombineOver), i < zox_tst_tuck_parts ? 0 : combine_over | combine_fit);
    }
    zox_add(e, CombineVox);
    zox_run(world, zox_id(combine_vox_system));
    // the shirt is a box 2 to 5 each way from row 3 up, the shorts 1 to 6 to row 5
    int out = 0, shorts = 0, other = 0, shown = 0;
    for (p.x = 1; p.x < 7; p.x++) for (p.y = 0; p.y < 6; p.y++) for (p.z = 1; p.z < 7; p.z++) {
        const byte value = getv_VoxelNode(zox_get(e, VoxelNode), zox_tst_skirt_depth, p);
        if (open && p.y > 2 && p.x > 3 && p.z < 3) {
            shown += p.x < 6 && value;
            continue;
        }
        const byte past = p.x < 2 || p.x > 5 || p.z < 2 || p.z > 5, side = p.x == 2 || p.x == 5 || p.z == 2 || p.z == 5;
        out += p.y > 2 && past && value;
        shorts += p.y < 3 && past && value;
        other += p.y > 2 && !past && side && !(value && color_rgb_equals(zox_get(e, ColorRGBs)->value[value - 1], zox_tst_skirt_cloth));
    }
    zox_tst_check(shown == open * 12, "[%i] of 12 of the shorts are in its open front", shown);
    zox_tst_check(!out && shorts == 60 && !other, "a side of the shorts the %s: they stand out past the shirt in [%i] places, under it [%i] of 60 are there, [%i] of its sides aren't its colour",
        leg ? "leg's" : "chest's", out, shorts, other);
    zox_delete(e);
    for (byte i = 0; i < 5; i++) {
        zox_delete(voxes[i]);
    }
}

static void zox_tst_combine_tuck_check(ecs* world) {
    zox_tst_tuck_body(world, 0, 0);
    zox_tst_tuck_body(world, 1, 0);
    zox_tst_tuck_body(world, 1, 1);
}
