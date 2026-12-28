// tst: pal_slot_once, a pal is in one slot of a bar: put in another it leaves the one it was in (sys/icon.c)
//  - an action bar with two slots both holding a pal, the second just changed (DataDirty), a third holding another pal
//  - the first lets the pal go and is asked to draw it empty, the one just filled and the other pal's slot stay
//  - a bar of another kind (no Actionbar) leaves both slots as they are
static byte zox_tst_pal_slot_once_ready(ecs* world) {
    (void) world;
    return 1;
}

static entity zox_tst_pal_slot(ecs* world, entity bar, entity pal) {
    const entity slot = zox_new();
    zox_add(slot, Slot);
    zox_set_parent(world, slot, bar);
    zox_link(world, slot, DataLink, pal);
    return slot;
}

static void zox_tst_pal_slot_once_check(ecs* world) {
    const entity pal = zox_new(), other = zox_new(), bar = zox_new(), plain = zox_new();
    zox_add(pal, PalOrder);
    zox_add(other, PalOrder);
    zox_add(bar, Actionbar);
    const entity old = zox_tst_pal_slot(world, bar, pal), fresh = zox_tst_pal_slot(world, bar, pal), apart = zox_tst_pal_slot(world, bar, other);
    zox_add(fresh, DataDirty);
    zox_run(world, zox_id(pal_slot_once_system));
    zox_tst_check(!zox_valid(zox_get_link(world, old, DataLink)), "the pal stayed in the slot it was in");
    zox_tst_check(zox_has(old, DataUpdate), "the slot the pal left was not asked to draw empty");
    zox_tst_check(zox_get_link(world, fresh, DataLink) == pal, "the slot the pal was put in lost it");
    zox_tst_check(zox_get_link(world, apart, DataLink) == other, "a slot of another pal was emptied");
    // not an action bar: the same pal may be shown in two
    const entity shown = zox_tst_pal_slot(world, plain, pal), also = zox_tst_pal_slot(world, plain, pal);
    zox_add(also, DataDirty);
    zox_run(world, zox_id(pal_slot_once_system));
    zox_tst_check(zox_get_link(world, shown, DataLink) == pal, "a slot out of an action bar was emptied");
    zox_delete(bar);
    zox_delete(plain);
    zox_delete(pal);
    zox_delete(other);
}
