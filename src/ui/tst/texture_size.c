// tst: texture_size_fixed, an element with FixToLayout gets a texture as big as its layout once that changed
//  - one without it, and one whose layout didn't change, keep theirs
//  - run: bash bsh/tst.sh texture_size_fixed
static void zox_tst_texture_size_check(ecs* world) {
    const char* names[3] = { "fixed", "not fixed", "unchanged" };
    for (byte i = 0; i < 3; i++) {
        const entity e = zox_new();
        zox_setv(e, LayoutSize, ((int2) { 37, 21 }));
        zox_setv(e, TextureSize, ((int2) { 5, 9 }));
        if (i != 1) {
            zox_add(e, FixToLayout);
        }
        if (i != 2) {
            zox_add(e, LayoutSizeUpdate);
        }
        zox_run(world, zox_id(texture_size_system));
        const int2 size = zox_getv(e, TextureSize), want = i ? (int2) { 5, 9 } : (int2) { 37, 21 };
        zox_tst_check(int2_equals(size, want), "[%s] has a texture of [%ix%i], not [%ix%i]", names[i], size.x, size.y, want.x, want.y);
        zox_delete(e);
    }
}
