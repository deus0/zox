// stones: a level of stepping stones that rise and fall one after the other, crossed by walking over them. Each stone is a
// solid box that moves, met where it is each frame
//  bash bsh/build.sh stones --run
#define body_radius 0.25f   // metres
#define body_height 1.6f
#define stone_count 5

zoxc_float(Beat);           // seconds a stone has been going, started a little behind the one before it
zox_tag(Stone);

// the floor, and stones in a line along z
static void spawn_stones(ecs* world, entity realm) {
    spawn_solid_box(world, realm, (float3) { 0, -0.5f, 0 }, (float3) { 24, 1, 24 }, quaternion_identity, (color) { 150, 150, 150, 0 });
    for (int i = 0; i < stone_count; i++) {
        const entity stone = spawn_solid_box(world, realm, (float3) { 0, 0.1f, -3 + 2.2f * i }, (float3) { 2, 0.2f, 2 }, quaternion_identity,
            (color) { 200 + 10 * i, 190, 120, 0 });
        zox_add(stone, Stone);
        zox_setv(stone, Beat, -0.7f * i);
    }
}

// each stone rises 0.4 metres and falls over 4 seconds. The beat of the next is 0.7 seconds behind, so the heights run along the line
void stone_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    init_delta_time();
    zox_sys_out(Beat);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Beat, beat);
        zox_sys_o(Position3D, position);
        beat->value += delta_time;
        position->value.y = 0.1f + 0.2f * (1 - cosf(beat->value * (float) M_PI / 2));
    }
    zox_sys_on_end();
} zoxd_system(stone_system);

// a realm is being made: its sun and sky, and its level
void stones_realm_event(iter* it) {
    zox_sys_world();
    const SkyPalette day = { { 150, 170, 190 }, { 200, 205, 210 } };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_day_sky(world, e, (color_rgb) { 230, 230, 230 }, day);
        spawn_stones(world, e);
    }
}

// the player's state changed: its body is made as it loads, then it plays
void stones_player_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (state->value == zox_player_state_loading) {
            spawn_capsule_walker(world, e, zox_get_link(world, zox_get_parent(world, e), RealmLink), 0, (float3) { 0, body_height, -6 },
                body_radius, body_height, (color_rgb) { 235, 130, 70 }, 0);
            zox_setv(e, PlayerStateTarget, zox_player_state_play_trigger);
        }
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "stones";
    zoxd_float(Beat);
    zoxd_tag(Stone);
    zox_game_camera_mode = zox_camera_state_third_person;
    orbit_distance = 3.5f;      // metres, nearer than the usual
    zox_system(stone_system, zoxp_update, [out] zoxgame.Beat, [out] transforms3.Position3D, [none] zoxgame.Stone);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(stones_realm_event, [none] realms.Realm, [none] core.Generating);
    zox_on_add(game_play_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);  // straight into a new realm
    zox_on_add(stones_player_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
}

// It shows five stones in a line on a gray floor, each rising and falling a little after the one before it, and a walker who crosses them
