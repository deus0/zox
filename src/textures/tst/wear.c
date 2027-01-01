// tst: texture_wear, clouds and scratches (fun/ground.c): soft patches and thin lines that meet at a texture's sides
//  - each is another by another seed and the same by the same, stays between what it's over and its own colour, and has no step at its sides
//  - clouds cover about the share they're told, the more the more; lines one way go that way
#define texture_wear_side 64

static void texture_wear_draw(color* data, float cover, float turn, uint seed) {
    const int2 size = int2_single(texture_wear_side);
    generate_texture_fill(data, size, (color) { 200, 200, 200, 255 });
    if (cover > 0) {
        draw_texture_clouds(data, size, int2_single(4), &(TextureCloud) { { 40, 40, 40, 255 }, cover, 0.2f, 1 }, seed);
    } else {
        draw_texture_scratches(data, size, 30, &(TextureScratch) { { 40, 40, 40, 255 }, 24, 1, turn, 2, 1 }, seed);
    }
}

// the mean step from each line of pixels to the next one, across or up: between which it's the largest within it, or at its seam, or the mean of all
enum { texture_wear_most, texture_wear_seam, texture_wear_mean };
static float texture_wear_step(const color* data, byte up, byte of) {
    const int side = texture_wear_side;
    float most = 0, seam = 0, sum = 0;
    for (int a = 0; a < side; a++) {
        float step = 0;
        for (int b = 0; b < side; b++) {
            const int next = (a + 1) % side;
            step += abs(data[up ? a * side + b : b * side + a].r - data[up ? next * side + b : b * side + next].r);
        }
        step /= side;
        sum += step;
        seam = step;
        most = a < side - 1 ? float_max(most, step) : most;
    }
    return of == texture_wear_most ? most : of == texture_wear_seam ? seam : sum / side;
}

static void zox_tst_texture_wear_check(ecs* world) {
    (void) world;
    static color is[texture_wear_side * texture_wear_side], other[texture_wear_side * texture_wear_side];
    const float covers[] = { 0.3f, 0.5f, 0.8f, 0 };
    float last = 0;
    for (int i = 0; i < 4; i++) {
        int out = 0, same = 0, unlike = 0, seams = 0;
        float on = 0;
        for (uint seed = 1; seed <= 8; seed++) {
            texture_wear_draw(other, covers[i], 0, seed + 1);
            texture_wear_draw(is, covers[i], 0, seed);
            same += !memcmp(is, other, sizeof(is));
            texture_wear_draw(other, covers[i], 0, seed);
            unlike += memcmp(is, other, sizeof(is)) != 0;
            // along lines only: from one line to the next any step is as likely
            for (byte up = 0; up < 1 + (covers[i] > 0); up++) {
                seams += texture_wear_step(is, up, texture_wear_seam) > texture_wear_step(is, up, texture_wear_most) * 1.1f;
            }
            for (int p = 0; p < texture_wear_side * texture_wear_side; p++) {
                out += is[p].r < 39 || is[p].r > 200 || is[p].a != 255;
                on += is[p].r < 199;
            }
        }
        on /= 8 * texture_wear_side * texture_wear_side;
        zox_tst_check(!same && !unlike && !out, "[%i] [%i] seeds are as the next, [%i] not the same twice, [%i] pixels out of its colours", i, same, unlike, out);
        zox_tst_check(!seams, "[%i] at [%i] of its sides the step is larger than any within", i, seams);
        zox_tst_check(!covers[i] || (on > last && fabsf(on - covers[i]) < 0.25f), "told to cover [%f] it covers [%f]", covers[i], on);
        last = on;
    }
    for (int turned = 0; turned < 2; turned++) {
        texture_wear_draw(is, 0, turned * 90, 3);
        const float across = texture_wear_step(is, 0, texture_wear_mean), up = texture_wear_step(is, 1, texture_wear_mean);
        zox_tst_check(turned ? across > up * 2 : up > across * 2, "lines turned [%i] aren't along that: a step of [%f] across, [%f] up", turned * 90, across, up);
    }
}
