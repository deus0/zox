// tst: instance_lod_again, an instance whose RenderDepth is set again just as its last one's lod is linked ends on the last
//  - by the real frames and every worker: each instance's depth is set by the one at the other end of them, so mostly by another
//    worker than the one that links its lod. The set of a worker merged before that one's was lost, and it drew at the old lod for
//    good (vines and torches as Block Res changed)
//  - run: bash bsh/tst.sh instance_lod_again
#define zox_tst_ila_count 256
#define zox_tst_ila_frames 12
zox_tag(TstLodAgain);
static entity zox_tst_ila_model, zox_tst_ila_meshes[2], zox_tst_ila[zox_tst_ila_count];
static int zox_tst_ila_now;

void tst_lod_again_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    if (zox_tst_ila_now && zox_tst_ila_now <= zox_tst_ila_frames) {
        for (int i = 0; i < it->count; i++) {
            zox_sys_i(Seed, index);
            zox_setv(zox_tst_ila[zox_tst_ila_count - 1 - index->value], RenderDepth, zox_tst_ila_now % 2);
        }
    }
    zox_sys_on_end();
} zoxd_system(tst_lod_again_system);

static byte zox_tst_instance_lod_again_ready(ecs* world) {
    if (!zox_tst_ila_model) {
        zox_tst_ila_model = zox_new();
        for (byte i = 0; i < 2; i++) {
            zox_tst_ila_meshes[i] = zox_new();
            zox_add(zox_tst_ila_meshes[i], Mesh);
            zox_setv(zox_tst_ila_meshes[i], RenderDepth, i);
            zox_set_parent(world, zox_tst_ila_meshes[i], zox_tst_ila_model);
        }
        for (int i = 0; i < zox_tst_ila_count; i++) {
            const entity e = zox_tst_ila[i] = zox_new();
            zox_add(e, TstLodAgain);
            zox_add(e, RendererInstance);
            zox_setv(e, Seed, i);
            zox_set_link(world, e, ModelLink, zox_tst_ila_model);
            zox_setv(e, RenderDepth, 0);
        }
        return 0;
    }
    zox_tst_progress(zox_tst_ila_now);
    // the last set, then the frames its link takes
    return ++zox_tst_ila_now > zox_tst_ila_frames + 4;
}

static void zox_tst_instance_lod_again_check(ecs* world) {
    int old = 0, depths = 0;
    for (int i = 0; i < zox_tst_ila_count; i++) {
        const byte depth = zox_getv(zox_tst_ila[i], RenderDepth);
        depths += depth == zox_tst_ila_frames % 2;
        old += zox_get_link(world, zox_tst_ila[i], InstanceLink) != zox_tst_ila_meshes[depth & 1];
        zox_delete(zox_tst_ila[i]);
    }
    zox_delete(zox_tst_ila_model);
    zox_tst_check(depths == zox_tst_ila_count, "[%i] of [%i] at the last depth set", depths, zox_tst_ila_count);
    zox_tst_check(!old, "[%i] of [%i] instances draw an older lod than their depth's", old, zox_tst_ila_count);
}

static void zox_tsts_instance_lod_again(ecs* world) {
    zoxd_tag(TstLodAgain);
    zox_system(tst_lod_again_system, zoxp_update, [in] core.Seed, [none] rendering.TstLodAgain);
    zox_tst_add("instance_lod_again", zox_tst_instance_lod_again_ready, zox_tst_instance_lod_again_check, 10);
    zox_tst_set_setup("instance_lod_again", NULL, 1);
    zox_tst_set_manual("instance_lod_again");
}
