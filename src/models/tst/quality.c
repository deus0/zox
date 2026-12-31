// tst: model_quality, how clean a form is (dbg/picture_quality.c) on views made by hand: a ball is calm, the same ball with a ridge down it isn't and only near it.
//  An outline of one curve has no bend, an S as many as it's made of
//  - run: bash bsh/tst.sh model_quality --module models
#define zox_tst_quality_size 200        // pixels a side, hundredths too
#define zox_tst_quality_ball 90.0f
#define zox_tst_quality_ridge 40        // how far right of its middle

// how far a ball is at each pixel, as a view has it: nearer is less
static PictureQuality zox_tst_quality_ball_of(float ridge, float* near_ridge, float* elsewhere) {
    const int side = zox_tst_quality_size, half = side / 2;
    float* off = calloc(side * side, sizeof(float)), *lumps = malloc(side * side * sizeof(float));
    byte* dots = malloc(side * side);
    for (int y = 0; y < side; y++) for (int x = 0; x < side; x++) {
        const float dx = x - half, dy = y - half, in = zox_tst_quality_ball * zox_tst_quality_ball - dx * dx - dy * dy, to = dx - zox_tst_quality_ridge;
        off[y * side + x] = in > 0 ? 1000 - sqrtf(in) - ridge * expf(-to * to / 2) : 0;
    }
    const PictureQuality q = picture_quality_measure(off, (int2) { side, side }, 0, side, 1, 1, lumps, dots);
    // its two sides turn, its top faces as the middle of them does
    *near_ridge = *elsewhere = 0;
    for (int x = zox_tst_quality_ridge - 5; x <= zox_tst_quality_ridge + 5; x++) {
        *near_ridge = fmaxf(*near_ridge, lumps[half * side + half + x]);
        *elsewhere = fmaxf(*elsewhere, lumps[half * side + half - x]);
    }
    free(off);
    free(lumps);
    free(dots);
    return q;
}

static int zox_tst_quality_bends(float waves) {
    float edge[zox_tst_quality_size];
    byte bends[zox_tst_quality_size] = { 0 };
    for (int y = 0; y < zox_tst_quality_size; y++) {
        edge[y] = 100 + 12 * sinf(waves * 2 * M_PI * y / zox_tst_quality_size);
    }
    PictureQuality q = { 0 };
    picture_quality_edge(edge, 0, zox_tst_quality_size, 1, &q, bends);
    int marked = 0;
    for (int y = 0; y < zox_tst_quality_size; y++) {
        marked += bends[y];
    }
    zox_tst_check(marked == q.bends, "[%i] bends are marked, not [%i]", marked, q.bends);
    return q.bends;
}

static void zox_tst_quality_check(ecs* world) {
    float near_ridge[2], elsewhere[2];
    const PictureQuality plain = zox_tst_quality_ball_of(0, &near_ridge[0], &elsewhere[0]), ridged = zox_tst_quality_ball_of(1, &near_ridge[1], &elsewhere[1]);
    const float calm = plain.turned / int_max(1, plain.places), rough = ridged.turned / int_max(1, ridged.places);
    const int curve = zox_tst_quality_bends(0.5f), once = zox_tst_quality_bends(1), thrice = zox_tst_quality_bends(3);
    zox_log("[tst] a ball turns away [%f] degrees, with a ridge [%f], on it [%f]; bends [%i %i %i]", calm, rough, near_ridge[1], curve, once, thrice);
    zox_tst_check(plain.places > 10000 && calm < 0.5f && !plain.lumps, "a ball turns away [%f] degrees and has [%i] lumps", calm, plain.lumps);
    zox_tst_check(near_ridge[1] > picture_quality_lump && ridged.lumps > 100, "a ridge turns away [%f] degrees and has [%i] lumps", near_ridge[1], ridged.lumps);
    zox_tst_check(fabsf(elsewhere[1] - elsewhere[0]) < 0.01f, "it's rougher across from its ridge too");
    zox_tst_check(curve == 0 && once == 1 && thrice == 5, "a curve, an S and three of them have [%i %i %i] bends, not 0, 1 and 5", curve, once, thrice);
}
