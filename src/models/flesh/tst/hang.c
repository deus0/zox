// tst: flesh_hang, fat that hangs lies lower: of two pads the same but for their hang, the one that hangs is thickest under its middle and has less
//  over it than the other, which is as thick over it as under
//  - run: bash bsh/tst.sh flesh_hang
#define zox_tst_hang_size 20            // half as long, in voxels

static float zox_tst_hang_thick(float hang, int y) {
    const ModelPad pad = { .along = float3_up, .across = float3_right, .size = (float2) { zox_tst_hang_size, zox_tst_hang_size }, .thick = 8, .hang = hang };
    return pad_thick(&pad, (float3) { 0, y, 0 });
}

static byte zox_tst_hang_ready(ecs* world) {
    return 1;
}

static void zox_tst_hang_check(ecs* world) {
    const int by = zox_tst_hang_size / 2;
    int peak[2] = { 0, 0 };
    for (int i = 0; i < 2; i++) {
        for (int y = -zox_tst_hang_size; y <= zox_tst_hang_size; y++) {
            peak[i] = zox_tst_hang_thick(i * 0.5f, y) > zox_tst_hang_thick(i * 0.5f, peak[i]) ? y : peak[i];
        }
    }
    const float clings = zox_tst_hang_thick(0, by), hangs = zox_tst_hang_thick(0.5f, by);
    zox_log("[tst] peaks at [%i %i], over the middle [%f %f]", peak[0], peak[1], clings, hangs);
    zox_tst_check(peak[0] == 0 && clings > 0 && clings == zox_tst_hang_thick(0, -by), "one that clings isn't the same over its middle as under it");
    zox_tst_check(peak[1] < 0, "one that hangs is thickest at [%i], not under its middle", peak[1]);
    zox_tst_check(hangs < clings, "one that hangs has [%f] over its middle, the other [%f]", hangs, clings);
}
