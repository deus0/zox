// a player's jump pressed: its action keeps when, till it's jumped or too long ago (sys/jump.c)
static void jump_pressed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_setv(it->entities[i], JumpPressed, zox_current_time);
    }
}
