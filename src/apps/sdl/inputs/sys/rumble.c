// a gamepad told to shake (inputs: rumble_player): sdl runs its motors for as long, in place of what they did
void gamepad_rumble_event(iter* it) {
    zox_sys_begin();
    zox_sys_in(Rumble);
    zox_sys_in(SdlGameController);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(Rumble, rumble);
        zox_sys_i(SdlGameController, controller);
        if (controller->value) {
            zox_sdl_gamepad_rumble(controller->value, (Uint16) (clampf(rumble->low, 0, 1) * 65535),
                (Uint16) (clampf(rumble->high, 0, 1) * 65535), (Uint32) (rumble->seconds * 1000));
        }
    }
}
