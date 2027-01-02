// A swing asked on a worker (ItemSwingAsked, sys/swing.c, sys/activate.c): its user's skeleton swings from the merge on
//  - a block item's places at what its user's ray hits, a sword's cuts
void item_swing_asked_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SwingTime);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SwingTime, time);
        const entity user = zox_get_parent(world, e);
        if (zox_valid(user) && !zox_has(user, Dead)) {
            const RaycastVoxelData* ray = zox_has(e, ItemBlock) ? raycast_of(world, user) : NULL;
            skeleton_swing_begin(world, user, e, zox_current_time, time->value, ray ? zox_swing_place : zox_swing_cut,
                ray ? ray->hit : float3_zero);
        }
        zox_remove(e, ItemSwingAsked);
    }
}
