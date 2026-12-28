// tst: gif_shades, a recorded frame's own colours (fun/gif.c): a smooth sky of 64 shades keeps them all, 5 bits a channel
//  made bands of it; one of thousands of colours has a full palette
//  - run: bash bsh/tst.sh gif_shades
#define zox_tst_gif_palette 18  // where a frame's colours begin: past its time and its image's place and size

static int zox_tst_gif_colors(const byte* rgb, int2 size, byte colors[768]) {
    FILE* file = tmpfile();
    if (!file) {
        return 0;
    }
    zox_gif_frame(file, rgb, size, 10);
    fseek(file, zox_tst_gif_palette, SEEK_SET);
    const size_t length = fread(colors, 3, 256, file);
    fclose(file);
    int distinct = 0;
    for (size_t i = 0; i < length; i++) {
        byte seen = 0;
        for (size_t j = 0; j < i; j++) {
            seen |= !memcmp(&colors[i * 3], &colors[j * 3], 3);
        }
        distinct += !seen;
    }
    return distinct;
}

static void zox_tst_gif_shades_check(ecs* world) {
    (void) world;
    static byte rgb[64 * 64 * 3];
    byte colors[768];
    for (int i = 0; i < 64 * 64; i++) {
        memset(&rgb[i * 3], 2 + (i % 64) * 4, 3);
    }
    // and the black of what's left over
    const int shades = zox_tst_gif_colors(rgb, (int2) { 64, 64 }, colors);
    zox_tst_check(shades == 65, "a sky of 64 shades recorded in [%i]", shades - 1);
    for (int i = 0; i < 64 * 64; i++) {     // greens and blues of every kind
        rgb[i * 3] = 0;
        rgb[i * 3 + 1] = (i % 64) * 4;
        rgb[i * 3 + 2] = (i / 64) * 4;
    }
    const int many = zox_tst_gif_colors(rgb, (int2) { 64, 64 }, colors);
    zox_tst_check(many > 200, "thousands of colours recorded in [%i]", many);
}
