// tst: flecs_up_threads, systems on the workers ask what's above their entities ([none] T(up), [none] !T(up)), every worker at once
//  - thousands of children two under the one with the tag, their own parents without it, so flecs searches up from each
//  - every frame one term finds them all and the other none. That search once took its memory from the world, not from its worker, and
//    two at once crashed it
#define zox_tst_up_count 4096
#define zox_tst_up_frames 100
zox_tag(TstUpHolder);
zox_tag(TstUpChild);
static int zox_tst_up_now, zox_tst_up_found, zox_tst_up_missed, zox_tst_up_wrong;
static entity zox_tst_up_root;

void tst_up_found_system(iter* it) {
    __atomic_add_fetch(&zox_tst_up_found, it->count, __ATOMIC_RELAXED);
} zoxd_system(tst_up_found_system);

void tst_up_not_system(iter* it) {
    __atomic_add_fetch(&zox_tst_up_missed, it->count, __ATOMIC_RELAXED);
} zoxd_system(tst_up_not_system);

static byte zox_tst_up_threads_ready(ecs* world) {
    if (!zox_tst_up_now) {
        zox_tst_up_root = zox_new();
        zox_add(zox_tst_up_root, TstUpHolder);
        for (int i = 0; i < zox_tst_up_count / 16; i++) {
            const entity middle = zox_new();
            zox_set_parent_non_fragment(world, middle, zox_tst_up_root);
            for (int j = 0; j < 16; j++) {
                const entity e = zox_new();
                zox_add(e, TstUpChild);
                zox_set_parent_non_fragment(world, e, middle);
            }
        }
    } else if (zox_tst_up_now > 1) {
        zox_tst_up_wrong += zox_tst_up_found != zox_tst_up_count || zox_tst_up_missed;
    }
    zox_tst_up_found = zox_tst_up_missed = 0;
    zox_tst_progress(zox_tst_up_now);
    return ++zox_tst_up_now > zox_tst_up_frames;
}

static void zox_tst_up_threads_check(ecs* world) {
    zox_tst_check(!zox_tst_up_wrong, "[%i] frames of [%i] some weren't found", zox_tst_up_wrong, zox_tst_up_frames);
    zox_delete(zox_tst_up_root);
}

static void zox_tsts_up_threads(ecs* world) {
    zoxd_tag(TstUpHolder);
    zoxd_tag(TstUpChild);
    zox_system(tst_up_found_system, zoxp_update, [none] TstUpChild, [none] TstUpHolder(up ChildOf));
    zox_system(tst_up_not_system, zoxp_update, [none] TstUpChild, [none] !TstUpHolder(up ChildOf));
    zox_tst_add("flecs_up_threads", zox_tst_up_threads_ready, zox_tst_up_threads_check, 60);
    zox_tst_set_setup("flecs_up_threads", NULL, 1);
}
