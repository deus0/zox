// tst: dyes, an owner's dyes from its theme (ins/dye.c): one a rarity, each found by it, each more vivid than the last
//  whatever the theme
//  - run: bash bsh/tst.sh dyes
#define zox_tst_dyes_themes 12
static entity zox_tst_dyes_owners[zox_tst_dyes_themes];

static byte zox_tst_dyes_ready(ecs* world) {
    if (!zox_tst_dyes_owners[0]) {
        for (byte i = 0; i < zox_tst_dyes_themes; i++) {
            zox_tst_dyes_owners[i] = zox_new();
            spawn_color_theme(world, zox_tst_dyes_owners[i], i + 1);
        }
        return 0;
    }
    return 1;
}

static void zox_tst_dyes_check(ecs* world) {
    entity dyes[5];
    zox_tst_check(!spawn_dyes(world, zox_new(), dyes), "dyes were made with no theme");
    int lost = 0, dull = 0;
    for (byte i = 0; i < zox_tst_dyes_themes; i++) {
        const entity owner = zox_tst_dyes_owners[i];
        zox_tst_check(spawn_dyes(world, owner, dyes) == 5, "theme [%i] has no dyes", i + 1);
        float last = -1;
        for (byte r = 0; r < 5; r++) {
            lost += find_dye(world, owner, r) != dyes[r];
            const float chroma = color_rgb_to_oklch(color_to_color_rgb(zox_getv(dyes[r], Color))).y;
            dull += chroma <= last;
            last = chroma;
        }
        zox_delete(owner);
    }
    zox_tst_dyes_owners[0] = 0;     // made again the next run
    zox_tst_check(!lost, "[%i] dyes aren't found by their rarity", lost);
    zox_tst_check(!dull, "[%i] dyes are no more vivid than the one under them", dull);
}
