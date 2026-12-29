// a player's drop pressed: its action keeps when, to tell a press from a hold (sys/drop.c)
static void drop_pressed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_setv(it->entities[i], DropPressed, zox_current_time);
    }
}
