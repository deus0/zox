// tst: item_swing_asked, a sword's swing asked on a worker is answered at the merge: the ask goes and the skeleton swings
static byte zox_tst_item_swing_asked_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_item_swing_asked_check(ecs* world) {
    const entity user = zox_new();
    const entity skeleton = zox_new();
    zox_add(skeleton, Skeleton);
    // the skeleton's swing fields before its first swing begins (skeleton_swing_begin reads SwingStart), a start
    //  unlike the run's time so the begin is not an early return
    zox_setv(skeleton, SwingStart, 0.0);
    zox_setv(skeleton, SwingSpeed, 0.25f);
    zox_setv(skeleton, SwingKind, zox_swing_cut);
    zox_link(world, user, SkeletonLink, skeleton);
    const entity item = zox_new();
    zox_add(item, Item);
    zox_add(item, Sword);
    zox_setv(item, Activate, zox_dirty_active);
    zox_setv(item, SwingTime, 0.5f);
    zox_set_parent_non_fragment(world, item, user);

    zox_tst_animation_run_at(world, zox_id(item_swing_system), 100.0);
    zox_tst_check(!zox_has(item, ItemSwingAsked), "the swing ask was not answered at the merge");
    zox_tst_check(zox_getv(skeleton, SwingAction) == item, "the skeleton's swing did not begin for the asked sword");
    zox_delete(user);
    zox_delete(skeleton);
}
