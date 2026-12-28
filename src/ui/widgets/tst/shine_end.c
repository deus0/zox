// tst: shine_end, the blocks marching round an icon go once it is no longer on (sys/shine.c)
//  - an icon off with a shine block under it, one on with a shine block, the system run on both
//  - the off icon's block goes, the on icon's stays
static byte zox_tst_shine_end_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_shine_end_check(ecs* world) {
    const entity off = zox_new(), on = zox_new(), off_block = zox_new(), on_block = zox_new();
    zox_add(on, IconOn);
    zox_add(off_block, IconShine);
    zox_add(on_block, IconShine);
    zox_set_parent(world, off_block, off);
    zox_set_parent(world, on_block, on);
    zox_run(world, zox_id(icon_shine_end_system));
    zox_tst_check(!zox_valid(off_block), "a block marched on round an icon that is off");
    zox_tst_check(zox_valid(on_block), "a block of an icon that is on was taken away");
    zox_delete(off);
    zox_delete(on);
}
