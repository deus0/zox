// the player's state changed (its core Dirty): its camera's blur and vignette lerp to the state's
void camera_player_state_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        entity camera = zox_get_link(world, e, CameraLink);
        if (!zox_valid(camera)) {
            if (!zox_has(e, Streamer)) {     // with no screen they have none (player_add_streamer)
                zox_loge("Player's camera is invalid [%s]", zox_sys_e_name);
            }
            continue;
        }
        // XR's camera has a vignette but no blur, cameras without post processing neither
        if (!zox_has(camera, CameraVignette)) {
            continue;
        }
        const byte blur = zox_has(camera, CameraBlur);
        if (state->value == zox_player_state_pause_begin) {
            zox_lerp_float(camera, CameraVignette, pause_vignette, 0.5f);
        } else if (state->value == zox_player_state_main_menu_begin) {
            zox_lerp_float(camera, CameraVignette, main_menu_vignette, 2.5f);
            if (blur) {
                zox_lerp_float(camera, CameraBlur, main_menu_blur, 2.5f);
            }
        } else if (state->value == zox_player_state_play_begin) {
            zox_lerp_float(camera, CameraVignette, game_vignette, 2.5f);
            if (blur) {
                zox_lerp_float(camera, CameraBlur, game_blur, 2.5f);
            }
        }
    }
}
