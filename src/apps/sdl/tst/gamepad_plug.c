// tst: sdl_gamepad_plug, a gamepad plugged in after the app started is spawned once and its buttons read
//  - sdl's own virtual gamepad, plugged in as a real one: sdl's event spawns it on the app (update_sdl_input)
//  - its A down reaches its zevice (gamepad_extract_system), let go too
//  - told to shake it shakes (rumble event), by what it's told
//  - unplugged it's gone
//  - run: bash bsh/tst.sh sdl_gamepad_plug
static int zox_tst_sgp_stage;
static SDL_JoystickID zox_tst_sgp_id;
static SDL_Joystick* zox_tst_sgp_joystick;

static Uint16 zox_tst_sgp_low, zox_tst_sgp_high;
static bool SDLCALL zox_tst_sgp_rumble(void* data, Uint16 low, Uint16 high) {
    (void) data;
    zox_tst_sgp_low = low > zox_tst_sgp_low ? low : zox_tst_sgp_low;       // 0 as it stops
    zox_tst_sgp_high = high > zox_tst_sgp_high ? high : zox_tst_sgp_high;
    return true;
}

// the sdl gamepads with the virtual one behind them, the last in found
static int zox_tst_sgp_count(ecs* world, entity* found) {
    int count = 0;
    iter it = zox_children(world, main_app);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, SdlGameController) &&
                SDL_GetGamepadID(zox_getv(e, SdlGameController)) == zox_tst_sgp_id) {
                *found = e;
                count++;
            }
        }
    }
    return count;
}

static byte zox_tst_sdl_gamepad_plug_ready(ecs* world) {
    zox_tst_waiting = "the app";
    if (!zox_valid(main_app)) {
        return 0;
    }
    entity gamepad = 0;
    const int count = zox_tst_sgp_stage ? zox_tst_sgp_count(world, &gamepad) : 0;
    zox_tst_progress(zox_tst_sgp_stage);
    switch (zox_tst_sgp_stage) {
        case 0: {
            // heard with no window in focus, as a hidden test's is
            SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
            SDL_VirtualJoystickDesc desc;
            SDL_INIT_INTERFACE(&desc);
            desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
            desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
            desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
            desc.Rumble = zox_tst_sgp_rumble;
            zox_tst_sgp_id = SDL_AttachVirtualJoystick(&desc);
            zox_tst_sgp_joystick = SDL_OpenJoystick(zox_tst_sgp_id);
            zox_tst_check(zox_tst_sgp_joystick, "no virtual gamepad [%s]", SDL_GetError());
            if (!zox_tst_sgp_joystick) {
                return 1;
            }
            break;
        }
        case 1:
            zox_tst_waiting = "the plugged in gamepad on the app";
            if (!count) {
                return 0;
            }
            SDL_SetJoystickVirtualButton(zox_tst_sgp_joystick, SDL_GAMEPAD_BUTTON_SOUTH, 1);
            break;
        case 2:
            zox_tst_waiting = "its A down";
            zox_tst_check(count == 1, "[%i] gamepads for one plugged in", count);
            if (!device_button_down(world, gamepad, zox_btn_a)) {
                return 0;
            }
            SDL_SetJoystickVirtualButton(zox_tst_sgp_joystick, SDL_GAMEPAD_BUTTON_SOUTH, 0);
            break;
        case 3:
            zox_tst_waiting = "its A let go";
            if (device_button_down(world, gamepad, zox_btn_a)) {
                return 0;
            }
            zox_set_data(gamepad, Rumble, ((Rumble) { 0.5f, 1, 0.1f }));
            break;
        case 4:
            zox_tst_waiting = "it to shake";
            if (!zox_tst_sgp_high) {
                return 0;
            }
            zox_tst_check(zox_tst_sgp_low == 32767 && zox_tst_sgp_high == 65535, "it shook by [%i] and [%i]", zox_tst_sgp_low,
                zox_tst_sgp_high);
            SDL_CloseJoystick(zox_tst_sgp_joystick);
            SDL_DetachVirtualJoystick(zox_tst_sgp_id);
            break;
        case 5:
            zox_tst_waiting = "the unplugged gamepad to go";
            return !count;
    }
    zox_tst_sgp_stage++;
    return 0;
}
