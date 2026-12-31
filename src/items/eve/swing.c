// A swing asked on a worker (ItemSwingAsked, sys/swing.c): its user's skeleton swings from the merge on
void item_swing_asked_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SwingTime);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SwingTime, time);
        const entity user = zox_get_parent(world, e);
        if (zox_valid(user) && !zox_has(user, Dead)) {
            skeleton_swing_begin(world, user, e, zox_current_time, time->value, zox_swing_cut, float3_zero);
        }
        zox_remove(e, ItemSwingAsked);
    }
}
