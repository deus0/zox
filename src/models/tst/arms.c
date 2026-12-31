// tst: model_arms, how thick a body's arms are along them and whether they hold together (dbg/picture_arms.c): two round arms by hand beside a trunk, as thick held out as held
//  down, and one with a cut through its wrist is broken there
//  - run: bash bsh/tst.sh model_arms --module models
#define zox_tst_arms_side 100           // voxels, hundredths too
#define zox_tst_arms_thick 7.0f
#define zox_tst_arms_length 50.0f
#define zox_tst_arms_cut 16             // from its tip

// out: degrees from hanging down
static PictureArm zox_tst_arms_of(float out, int cut) {
    const int side = zox_tst_arms_side;
    PictureVoxels v = { .side = side, .grid = calloc(side * side * side, 1) };
    PictureRow* rows = malloc(side * sizeof(PictureRow));
    for (int i = 0; i < side; i++) {
        rows[i] = (PictureRow) { 45, 55, 45, 55 };
    }
    const float a = out * degreesToRadians;
    const float3 from = { 38, 85, 50 }, line = { -sinf(a), -cosf(a), 0 };
    for (int x = 0; x < side; x++) for (int y = 0; y < side; y++) for (int z = 0; z < side; z++) {
        const float3 off = float3_sub((float3) { x, y, z }, from);
        const float along = float3_dot(off, line), to_tip = zox_tst_arms_length - along;
        const byte in = along >= 0 && to_tip >= 0 && float3_length(float3_sub(off, float3_scale(line, along))) <= zox_tst_arms_thick * 0.5f;
        v.grid[(x * side + y) * side + z] = in && !(cut && to_tip > cut && to_tip < cut + 4);
    }
    const PictureShape shape = { .rows = rows, .low = 0, .high = side, .chin = 95 };
    const PictureArm arm = picture_arm_measure(&v, &shape, -1);
    free(rows);
    free(v.grid);
    return arm;
}

static void zox_tst_arms_check(ecs* world) {
    const PictureArm down = zox_tst_arms_of(0, 0), held = zox_tst_arms_of(30, 0), cut = zox_tst_arms_of(30, zox_tst_arms_cut);
    zox_log("[tst] arms [%.1f] down and [%.1f] out at the thinnest, one cut at [%.1f]", down.thinnest, held.thinnest, cut.gap);
    zox_tst_check(!down.gap && !held.gap, "a whole arm is broken [%.1f %.1f] from its tip", down.gap, held.gap);
    zox_tst_check(fabsf(down.thinnest - zox_tst_arms_thick) < 0.7f, "an arm [%.1f] thick is [%.1f] held down", zox_tst_arms_thick, down.thinnest);
    zox_tst_check(fabsf(held.thinnest - down.thinnest) < 0.7f, "it's [%.1f] held out and [%.1f] down", held.thinnest, down.thinnest);
    zox_tst_check(fabsf(cut.gap - zox_tst_arms_cut) < 2, "an arm cut [%i] from its tip is broken at [%.1f]", zox_tst_arms_cut, cut.gap);
}
