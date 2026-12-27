// TODO: Make it louder based on velocity of land
static void land_sound_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        spawn_sound_effect(world, sound_effect_land, it->entities[i]);
    }
}

// a player's character landing shakes its gamepad
static void land_rumble_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        rumble_player(world, zox_get_link(world, it->entities[i], PlayerLink), land_rumble);
    }
}

static void landed_cleanup_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], Landed);
    }
}
