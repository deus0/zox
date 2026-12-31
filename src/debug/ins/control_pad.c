// the second player's gamepad, scripted (pad, stick), so a game two play on one screen is played from a script (--splitscreen)
//  - a device without prefab_gamepad's SdlGameController: with no sdl behind it that one's taken for unplugged
static entity control_pad_find(ecs* world) {
    entity found = 0;
    zox_each_begin(ControlPad);
        found = e;
    zox_each_end();
    return found;
}

// made as soon as there's a second player: what's written on it the frame it's made is lost
static void control_pad_step(ecs* world) {
    if (players_playing < 2 || zox_xr_active) {
        return;
    }
    const entity player = zox_players[1];
    if (zox_valid(zox_get_link(world, player, GamepadLink))) {
        return;
    }
    const entity e = zox_ins(world, prefab_device);
    zox_add(e, ControlPad);
    zox_set_unique_name(e, "control_gamepad");
    zox_add(e, Gamepad);
    zox_setv(e, Target, 0);
    prefab_add_navigator(world, e);
    zox_set_parent(world, e, player);
    zox_remove(e, Disabled);
    for (byte i = 0; i <= zox_btn_rt; i++) {
        spawn_device_button(world, prefab_zevice_button, e, i, i);
    }
    spawn_zevice_stick(world, e, zox_device_stick_left, 0);
    spawn_zevice_stick(world, e, zox_device_stick_right, 1);
    zox_link(world, player, GamepadLink, e);
    zox_setv(player, DeviceMode, zox_device_mode_gamepad);
}

static void control_pad_button_set(ecs* world, byte type, byte held) {
    const entity pad = control_pad_find(world);
    if (!pad) {
        return;
    }
    iter it = zox_children(world, pad);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, ZeviceButton) && zox_getv(e, DeviceButtonType) == type) {
                zox_setm(e, ZeviceButton, process_input_button(zox_getv(e, ZeviceButton), held));
            }
        }
    }
}

// (a device's stick is positive to the left)
static void control_pad_stick_set(ecs* world, byte type, float2 push) {
    const entity pad = control_pad_find(world);
    if (!pad) {
        return;
    }
    iter it = zox_children(world, pad);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, ZeviceStick) && zox_getv(e, DeviceButtonType) == type) {
                zox_setm(e, ZeviceStick, ((float2) { -push.x, push.y }));
            }
        }
    }
}
