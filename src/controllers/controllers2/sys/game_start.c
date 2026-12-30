entity spawn_character2_player(ecs *world, const entity prefab, entity realm) {
    entity e = spawn_character2(world, prefab, realm, float2_zero);
    // zox_instance(prefab_player_character2D) // child prefabs don't seem to inherit tags ??
    zox_name("character2_player");
    return e;
}

#define game2_journal_wait 0.05     // seconds between looks for a character its journal loads

// its character is its journal's (characters/player_characters, loaded at the save phase, disabled), else a new one that
//  starts it
void player_start_game2D_delayed(ecs *world, entity player) {
    if (!zox_valid(player) || zox_has(player, CharacterJournalFailed)) {
        return;     // the game ends, back to the menu
    }
    if (zox_has(player, CharacterJournalLoad)) {
        delay_event(world, &player_start_game2D_delayed, player, game2_journal_wait);
        return;
    }
    const entity realm = zox_get_link(world, zox_get_parent(world, player), RealmLink);
    entity character = zox_get_link(world, player, CharacterLink);
    if (zox_valid(character)) {
        zox_enable(character);
        dress_character2(world, character, zox_get_prefab(world, character), realm);
    } else {
        character = spawn_character2_player(world, prefab_game2_player, realm);
        zox_add(character, CharacterJournalBind);
    }
    zox_link(world, character, PlayerLink, player);
    zox_link(world, player, CharacterLink, character);
    entity camera = zox_get_link(world, player, CameraLink);
    if (!zox_valid(camera)) {
        zox_loge("Camera is gone from player.");
        return;
    }
    // set camera2D data
    zox_add(camera, CameraFollower2);
    zox_set(camera, Position3D, { { 0, 0, 1 } });
    zox_set(camera, Rotation3D, { quaternion_from_euler((float3) { 0, 0 * degreesToRadians, 0 }) });
    zox_set(camera, Euler, { { 0, 0 * degreesToRadians, 0 } });
    zox_set(camera, EternalRotation, { float4_identity });
    // character-camera
    zox_link(world, character, CameraLink, camera);
    zox_link(world, camera, CharacterLink, character);
    zox_set_link(world, camera, CameraTarget, character);
    zox_setv(player, PlayerStateTarget, zox_player_state_play_trigger);     // its character and camera made: it plays
}

// the 2D player's state changed (its core Dirty)
void player_game2_start_event(iter* it) {
    double game_load_player_delay = 0.2; // 1.1;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (!(state->value == zox_player_state_loading))
        {
            continue;
        }
        char name[32];
        const entity realm = zox_get_link(world, zox_get_parent(world, e), RealmLink);
        if (zox_valid(realm) && zox_has(realm, FolderPath) &&
            has_save_game_file(zox_get(realm, FolderPath)->value, get_player_journal_file(e, name, sizeof(name)))) {
            zox_add(e, CharacterJournalLoad);
        }
        double delay = game_load_player_delay + game_load_fade_transition_time;
        delay_event(
            world,
            &player_start_game2D_delayed,
            e,
            delay);
    }
}
