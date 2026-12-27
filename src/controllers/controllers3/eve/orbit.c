// the orbit camera's input map is on while a player's camera orbits: the wheel is its zoom then, not the actionbar's step
static void set_orbit_camera_map(ecs* world, entity player, entity camera) {
    set_input_map(world, player, zox_id(MapOrbitCamera),
        zox_valid(camera) && zox_has(camera, CameraState) && zox_getv(camera, CameraState) == zox_camera_state_third_person);
}

// a camera's mode set, for the players looking through it
static void orbit_camera_mode_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_each_linked(world, CameraLink, it->entities[i], e) {
            if (zox_has(e, Player)) {
                set_orbit_camera_map(world, e, it->entities[i]);
            }
        }
    }
}

// a player given a camera already in its mode
static void orbit_camera_linked_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        set_orbit_camera_map(world, it->entities[i], zox_get_link(world, it->entities[i], CameraLink));
    }
}
