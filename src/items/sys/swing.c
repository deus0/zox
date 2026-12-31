// NOTE: A sword used (Activate, its press): a swing is asked here on a worker with the ItemSwingAsked tag, one observer
//  answers it at the merge (eve/swing.c), the only writer of the skeleton's swing fields
void item_swing_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Activate);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Activate, activate);
        if (activate->value != zox_dirty_active) {
            continue;
        }
        zox_add(e, ItemSwingAsked);
    }
    zox_sys_on_end();
} zoxd_system(item_swing_system);
