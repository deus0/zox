// a user quest changed (Dirty: given, its count, done or not again) or was handed in: its givers' markers show it
void zox_event_quest_marker(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        set_quest_givers_markers(world, e);
    }
}
