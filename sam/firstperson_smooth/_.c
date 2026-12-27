// firstperson_smooth: a smooth land seen through your own eyes. WASD walks, the mouse looks, space jumps
//  bash bsh/build.sh firstperson_smooth --run
#define body_radius 0.25f   // metres
#define body_height 1.0f

// a realm is being made: its sun and sky are part of it
void firstperson_smooth_realm_event(iter* it) {
    zox_sys_world();
    const SkyPalette day = { { 120, 180, 230 }, { 190, 215, 235 } };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_sun(world, e, (color_rgb) { 230, 120, 70 });
        const entity game = zox_get_link(world, e, GameLink), sky = spawn_skybox(world, game, shader_skybox);
        initialize_game_sky(world, game, sky, day, day);     // its colours in the menus, and in play
    }
}

// a body in the middle of the land, made of capsules
static void spawn_walker(ecs* world, entity player, entity realm, entity terrain) {
    const float2 size = zox_getv(terrain, Size2);
    const float ground = collider_height_at(zox_get(terrain, PolyHeights)->value, zox_getv(terrain, PolyCells), size, size.x / 2, size.y / 2);
    const entity e = spawn_character3_player(world, prefab_character3, player, realm, terrain, zox_getv(realm, Seed),
        (float3) { 0, ground + body_height, 0 }, quaternion_identity, "walker");
    zox_remove(e, DisableMovement);     // no chunks to wait for
    zox_remove(e, MovementLocks);
    zox_add(e, PlayerCharacter);
    zox_setv(e, Euler, float3_zero);
    zox_setv(e, FlyMode, 0);
    zox_setv(e, GenerateCharacter, 0);      // its body's made here, not from parts
    zox_setv(e, Bounds3D, ((float3) { body_radius, body_height / 2, 0.15f }));
    spawn_capsule_collider(world, e, body_radius, body_height, float3_zero);
    spawn_capsule_body(world, e, body_height, 30, (color_rgb) { 235, 130, 70 }, 1);  // no head drawn: the camera is its eyes
}

// the player's state changed: its body is made as it loads, then it plays. The land is the engine's (zox_game_mode_poly)
void firstperson_smooth_player_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (state->value == zox_player_state_loading) {
            const entity realm = zox_get_link(world, zox_get_parent(world, e), RealmLink);
            spawn_walker(world, e, realm, zox_get_child_by_id(world, realm, zox_id(PolyTerrain)));
            zox_setv(e, PlayerStateTarget, zox_player_state_play_trigger);
        }
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "firstperson_smooth";
    zox_game_type = zox_game_mode_poly;
    zox_game_camera_mode = zox_camera_state_first_person;
    poly_terrain_cells = int2_single(128);
    poly_terrain_size = (float2) { 256, 256 };      // metres
    poly_terrain_height = 32;
    poly_terrain_peak = 0;      // hills, no mountain in the middle
    zox_vignette = 0;       // the menus' dark corners and grain
    zox_noise_strength = 0;
    add_touch_button(world, (TouchButton) { .click = { &button_event_jump }, .corner = float2_bottom_right, .graph = texture_graph_arrow });
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(firstperson_smooth_realm_event, [none] realms.Realm, [none] core.Generating);
    zox_on_add(game_play_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);  // straight into a new realm
    zox_on_add(firstperson_smooth_player_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
}

// It shows green hills from the eyes of whoever walks on them
