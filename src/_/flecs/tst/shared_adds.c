// tst: flecs_shared_adds, thousands of entities on every worker add to one value of another entity, in place
//  - logs how many adds were lost: two workers read the same number, both add to it and one's is written over
//  - each adding to its own value loses none, that's what is checked
#define zox_tst_sa_count 4096
#define zox_tst_sa_frames 60
zoxc_int(TstOwnAdds);
zoxc_int(TstSharedAdds);
static entity zox_tst_sa_shared, zox_tst_sa_all[zox_tst_sa_count];
static int zox_tst_sa_now, zox_tst_sa_ran;

void tst_shared_adds_system(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(TstOwnAdds);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(TstOwnAdds, own);
        own->value++;
        zox_getm(zox_tst_sa_shared, TstSharedAdds)->value++;
    }
    __atomic_add_fetch(&zox_tst_sa_ran, it->count, __ATOMIC_RELAXED);
} zoxd_system(tst_shared_adds_system);

static byte zox_tst_shared_adds_ready(ecs* world) {
    if (!zox_tst_sa_now) {
        zox_tst_sa_shared = zox_new();
        zox_setv(zox_tst_sa_shared, TstSharedAdds, 0);
        for (int i = 0; i < zox_tst_sa_count; i++) {
            zox_tst_sa_all[i] = zox_new();
            zox_setv(zox_tst_sa_all[i], TstOwnAdds, 0);
        }
    }
    zox_tst_progress(zox_tst_sa_now);
    return ++zox_tst_sa_now > zox_tst_sa_frames;
}

static void zox_tst_shared_adds_check(ecs* world) {
    int own = 0;
    for (int i = 0; i < zox_tst_sa_count; i++) {
        own += zox_getv(zox_tst_sa_all[i], TstOwnAdds);
        zox_delete(zox_tst_sa_all[i]);
    }
    zox_log("[tst] [metric] flecs_shared_adds: of [%i] adds [%i] lost on one shared value, [%i] on their own", zox_tst_sa_ran,
        zox_tst_sa_ran - zox_getv(zox_tst_sa_shared, TstSharedAdds), zox_tst_sa_ran - own);
    zox_tst_check(zox_tst_sa_ran >= zox_tst_sa_count * (zox_tst_sa_frames - 1), "only [%i] adds ran", zox_tst_sa_ran);
    zox_tst_check(own == zox_tst_sa_ran, "[%i] of [%i] adds to their own value were lost", zox_tst_sa_ran - own, zox_tst_sa_ran);
    zox_delete(zox_tst_sa_shared);
}

static void zox_tsts_shared_adds(ecs* world) {
    zoxd_int(TstOwnAdds);
    zoxd_int(TstSharedAdds);
    zox_system(tst_shared_adds_system, zoxp_update, [out] TstOwnAdds);
    zox_tst_add("flecs_shared_adds", zox_tst_shared_adds_ready, zox_tst_shared_adds_check, 10);
    zox_tst_set_setup("flecs_shared_adds", NULL, 1);
    zox_tst_set_manual("flecs_shared_adds");
}
