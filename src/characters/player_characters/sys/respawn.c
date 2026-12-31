// NOTE: Detects character death and respawns when needed
void player3_respawn_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(PlayerStateDirty);
    zox_sys_out(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(PlayerStateDirty, dirty);
        zox_sys_o(PlayerState, state);
        // Playing happily!
        entity character = zox_get_link(world, e, CharacterLink);
        if (state->value == zox_player_state_playing || state->value == zox_player_state_paused ||
            state->value == zox_player_state_sleeping) {
            byte is_character_dead =
                zox_valid(character) &&
                zox_has(character, Dead);
            if (is_character_dead) {
                // start respawn timer!
                //  + active red overlay
                state->value = zox_player_state_respawn_begin;
                dirty->value = zox_dirty_trigger;
                zox_add(e, Dirty);
                if (dbg_log) {
                    zox_log("Respawn [begin] (character dead)");
                }
                // Position camera above looking at character?
                // zox_set(camera->value, Position3D, { float3_single(4) });
            }
        } else if (state->value == zox_player_state_respawning) {
            byte is_character_alive =
                zox_valid(character) &&
                !zox_has(character, Dead);
            if (is_character_alive) {
                zox_loge("Respawn [cancel] as character alive??? [%s]",
                    zox_getn(character));
                state->value = zox_player_state_play_trigger;
                dirty->value = zox_dirty_trigger;
                zox_add(e, Dirty);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(player3_respawn_system);
