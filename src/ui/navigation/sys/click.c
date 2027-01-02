// todo: reuse parts of zevice_click_system in this
// this is now from zevice
void device_click_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    zox_sys_out(ClickingEntity);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Target, target);
        zox_sys_o(ClickingEntity, clicking);
        if (!zox_valid(target->value) ||
            zox_has(target->value, Invisible)
        ) {
            continue;
        }
        entity player = zox_get_parent(world, e);
        if (!zox_valid(player)) {
            continue;
        }
        byte input_type = 0;
        zox_each_child(world, e, 0, e2) {
            if (!zox_has(e2, ZeviceButton) || !zox_has(e2, DeviceButtonType)) {
                continue;
            }
            if (zox_has(e2, Disabled)) {
                continue;
            }
            byte button_type = zox_getv(e2, DeviceButtonType);
            if (button_type == zox_btn_a) {
                byte clicked = zox_getv(e2, ZeviceButton);
                if (devices_get_pressed_this_frame(clicked)) {
                    input_type = 1;
                } else if (devices_get_released_this_frame(clicked)) {
                    input_type = 2;
                }
            }
        }
        if (!input_type) {
            continue;
        }
        // used for virtual joysticks to see if a t arget was raycasted, todo: move to raycast system
        // raycasterResult->value = target->value || windowRaycasted->value;
        // released
        // First Clicked
        if (input_type == 1) {
            byte drag_mode = player_drag_mode(world, player);
            element_press(world, player, &clicking->value, target->value, drag_mode);
            if (dbg_log) {
                zox_log("Began Click [%s]", zox_getn(target->value));
            }
            if (dbg_log && zox_valid(target->value) && zox_has(target->value, Dragable)) {
                zox_log("Dragging UI [%s] Mode [%i]", zox_getn(target->value), drag_mode);
            }
        } else if (input_type == 2) {
            element_release(world, player, &clicking->value, target->value);
            if (dbg_log) {
                zox_log("Released Click [%s]", zox_getn(target->value));
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(device_click_system);
