#ifdef zox_sdl

void initialize_sdl_gamepads(ecs *world, entity app) {
    byte dbg_log = 0;
    const int count = zox_num_gamepads();
    if (dbg_log) {
        zox_log("Startup Gamepads: [%d]", count);
    }
    for (int i = 0; i < count; i++) {
        SDL_JoystickID id = zox_get_gamepad(i);
        if (!zox_is_gamepad(id)) {
            continue;
        }
        zox_sdl_gamepad* controller = zox_sdl_gamepad_open(id);
        if (!controller) {
            zox_loge("Gamepad [%i] didn't open [%s]", id, SDL_GetError());
            continue;
        }
        if (dbg_log) {
            zox_log("   - Startup Gamepad [%s]", zox_sdl_gamepad_name(controller));
        }
        spawn_gamepad_sdl_controller(world, app, controller);
    }
}

#else

void initialize_sdl_gamepads(ecs *world, entity app) { }

#endif
