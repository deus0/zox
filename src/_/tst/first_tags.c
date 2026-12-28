// tst: first_tags, a pair's first Dirty ever gives a frame of Update (zoxd_system_dirty, src/_/flecs/mcr/dirty.c)
//  - a pair of the test's own on a bare entity, its systems the last ones made: nothing awake runs after them. With Dirty's
//    system first, Update's woke right after it in the same frame and took Update off before anything saw it
//  - run: bash bsh/tst.sh first_tags
zoxc_dirty(TstFirst);
zoxc_system_dirty(TstFirst);
static entity zox_tst_first_tags_e = 0;
static byte zox_tst_first_tags_frame = 0;

static byte zox_tst_first_tags_ready(ecs* world) {
    if (!zox_tst_first_tags_e) {
        zoxd_dirty(TstFirst);
        zoxd_system_dirty(TstFirst);
        zox_tst_first_tags_e = zox_new();
        zox_add(zox_tst_first_tags_e, TstFirstDirty);
        return 0;
    }
    const entity e = zox_tst_first_tags_e;
    const byte frame = ++zox_tst_first_tags_frame;
    zox_tst_check(!zox_has(e, TstFirstDirty), "Dirty is still on, frame [%i] after it", frame);
    zox_tst_check(zox_has(e, TstFirstUpdate) == (frame == 1), "Update is on [%i], frame [%i] after Dirty",
        zox_has(e, TstFirstUpdate), frame);
    return frame == 2;
}

static void zox_tst_first_tags_check(ecs* world) {
    zox_delete(zox_tst_first_tags_e);
}
