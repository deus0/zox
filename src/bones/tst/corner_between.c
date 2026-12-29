// tst: corner_between, a corner where parts that aren't joined meet (a chest and an upper arm) moves with the one between
//  them alone: with the two most of its voxels are, a face of the arm had a corner of the chest's and was drawn out as it swung
//  - a corner's 8 voxels: a chest, a shoulder under it, an arm under that; asked for each one's face, all the same
//  - run: bash bsh/tst.sh corner_between
static void zox_tst_corner_between_check(ecs* world) {
    (void) world;
    const byte parents[3] = { 255, 0, 1 };      // (chest, shoulder, arm)
    const byte three[8] = { 0, 0, 0, 1, 2, 2, 2, 255 }, two[8] = { 0, 0, 0, 1, 255, 255, 255, 255 };
    bone_parts b = { .grid = three, .length = 2, .size = 1, .parents = parents, .bones = 3 };
    for (byte face = 0; face < 3; face++) {
        const byte4 w = bone_parts_vertex(&b, (float3) { 1, 1, 1 }, face);
        zox_tst_check((w.x == 1 && !w.z) || (w.y == 1 && w.z == 255), "bone [%i]'s face: the corner is of [%i] and [%i] by [%i], the shoulder's alone",
            face, w.x, w.y, w.z);
    }
    // two joined parts still blend
    b.grid = two;
    const byte4 w = bone_parts_vertex(&b, (float3) { 1, 1, 1 }, 0);
    zox_tst_check(w.x != w.y && w.z > 0 && w.z < 255, "a chest and shoulder's corner is of [%i] and [%i] by [%i]", w.x, w.y, w.z);
}

static byte zox_tst_corner_between_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tsts_corner_between(void) {
    zox_tst_add("corner_between", zox_tst_corner_between_ready, zox_tst_corner_between_check, 10);
    zox_tst_set_setup("corner_between", NULL, 1);
    zox_tst_set_manual("corner_between");
}
