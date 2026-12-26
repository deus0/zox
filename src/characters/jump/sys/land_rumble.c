// a player's character landing shakes its gamepad
void land_rumble_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LandState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LandState, state);
        if (state->value == land_state_active) {
            rumble_player(world, zox_get_link(world, e, PlayerLink), land_rumble);
        }
    }
    zox_sys_on_end();
} zoxd_system(land_rumble_system);
