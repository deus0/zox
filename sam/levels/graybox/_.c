// graybox: a level of plain boxes to walk and jump round in. WASD walks, the mouse looks, space jumps
//  bash bsh/build.sh graybox --run
#define body_radius 0.25f   // metres
#define body_height 1.6f

typedef struct {
    float3 middle, size;    // metres
    float tilt;             // degrees up along x: a ramp
    byte shade;
} sample_box;

static const sample_box level[] = {
    { { 0, -0.5f, 0 }, { 24, 1, 24 }, 0, 150 },         // the floor, its top at 0
    { { 0, 1.5f, -12 }, { 24, 3, 0.5f }, 0, 110 }, { { 0, 1.5f, 12 }, { 24, 3, 0.5f }, 0, 110 },      // walls
    { { -12, 1.5f, 0 }, { 0.5f, 3, 24 }, 0, 95 }, { { 12, 1.5f, 0 }, { 0.5f, 3, 24 }, 0, 95 },
    { { 8, 0.75f, 8 }, { 6, 1.5f, 6 }, 0, 130 },        // a platform, and the ramp up to it
    { { 3.1f, 0.65f, 8 }, { 4.5f, 0.2f, 3 }, 20, 170 },
    { { -4, 0.4f, 5 }, { 0.8f, 0.8f, 0.8f }, 0, 200 }, { { -3.8f, 1.2f, 5.1f }, { 0.8f, 0.8f, 0.8f }, 0, 210 },   // crates
    { { 1.5f, 0.2f, 3 }, { 2, 0.4f, 2 }, 0, 180 },      // a step
};

// a realm is being made: its sun and sky, and its level
void graybox_realm_event(iter* it) {
    zox_sys_world();
    const SkyPalette day = { { 150, 170, 190 }, { 200, 205, 210 } };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_day_sky(world, e, (color_rgb) { 230, 230, 230 }, day);
        for (uint j = 0; j < sizeof(level) / sizeof(*level); j++) {
            const sample_box* box = &level[j];
            spawn_solid_box(world, e, box->middle, box->size,
                quaternion_from_axis_angle((float3) { 0, 0, 1 }, box->tilt * degreesToRadians), (color) { box->shade, box->shade, box->shade, 0 });
        }
    }
}

// the player's state changed: its body is made as it loads, then it plays
void graybox_player_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (state->value == zox_player_state_loading) {
            spawn_capsule_walker(world, e, zox_get_link(world, zox_get_parent(world, e), RealmLink), 0, (float3) { 0, body_height, -5 },
                body_radius, body_height, (color_rgb) { 235, 130, 70 }, 1);     // no head drawn: the camera is its eyes
            zox_setv(e, PlayerStateTarget, zox_player_state_play_trigger);
        }
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "graybox";
    zox_game_camera_mode = zox_camera_state_first_person;
    add_touch_button(world, (TouchButton) { .click = { &button_event_jump }, .corner = float2_bottom_right, .graph = texture_graph_arrow });
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(graybox_realm_event, [none] realms.Realm, [none] core.Generating);
    zox_on_add(game_play_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);  // straight into a new realm
    zox_on_add(graybox_player_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
}

// It shows a gray room with a ramp up to a platform, a step and two crates
