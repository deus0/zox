void free_camera_toggle_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        entity camera = zox_get_link(world, e, CameraLink);
        if (!zox_valid(camera) ||
            !zox_has(camera, CanRoam))
        {
            continue;
        }
        /*if (state->value != zox_player_state_playing || !zox_valid(camera->value)) {
            continue;
        }
        byte camera_state = zox_getv(camera->value, CameraState);
        if (camera_state != zox_camera_state_free) {
            continue;
        }*/
        byte is_triggered = 0;
        entity mouse = 0;
        zox_each_child(world, e, zox_id(Device), e2) {
            if (zox_has(e2, Disabled)) {
                continue;
            }
            zox_each_child(world, e2, 0, e3) {
                if (zox_has(e3, Disabled)) {
                    continue;
                }
                // a right press over ui is the ui's (an editor's pan view drags with it), unless roaming already
                const byte over_ui = zox_has(e3, Target) && zox_valid(zox_getv(e3, Target)) && !zox_has(camera, Roaming);
                if (zox_has(e3, ZevicePointerRight) && !over_ui) {
                    byte click = zox_getv(e3, ZevicePointerRight);
                    if (devices_get_pressed_this_frame(click)) {
                        is_triggered = 1;
                        mouse = e2;
                    }
                }
            }
        }
        if (is_triggered && mouse) {
            byte roaming = zox_has(camera, Roaming);
            roaming = !roaming;
            zox_set(mouse, MouseLock, { roaming });
            if (roaming) {
                zox_add(camera, Roaming);
            } else {
                zox_remove(camera, Roaming);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(free_camera_toggle_system);
