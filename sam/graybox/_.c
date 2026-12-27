// graybox: a level of plain boxes to walk and jump round in. WASD walks, the mouse looks, space jumps
//  bash bsh/build.sh graybox --run
#define body_radius 0.25f   // metres
#define body_height 1.6f

typedef struct {
    float3 middle, size;    // metres
    float tilt;             // degrees up along x: a ramp
    byte shade;
} level_box;

static const level_box level[] = {
    { { 0, -0.5f, 0 }, { 24, 1, 24 }, 0, 150 },         // the floor, its top at 0
    { { 0, 1.5f, -12 }, { 24, 3, 0.5f }, 0, 110 }, { { 0, 1.5f, 12 }, { 24, 3, 0.5f }, 0, 110 },      // walls
    { { -12, 1.5f, 0 }, { 0.5f, 3, 24 }, 0, 95 }, { { 12, 1.5f, 0 }, { 0.5f, 3, 24 }, 0, 95 },
    { { 8, 0.75f, 8 }, { 6, 1.5f, 6 }, 0, 130 },        // a platform, and the ramp up to it
    { { 3.1f, 0.65f, 8 }, { 4.5f, 0.2f, 3 }, 20, 170 },
    { { -4, 0.4f, 5 }, { 0.8f, 0.8f, 0.8f }, 0, 200 }, { { -3.8f, 1.2f, 5.1f }, { 0.8f, 0.8f, 0.8f }, 0, 210 },   // crates
    { { 1.5f, 0.2f, 3 }, { 2, 0.4f, 2 }, 0, 180 },      // a step
};

// a cube drawn at its size, and solid: what a capsule meets is a SolidBox's Bounds3D, half its size
static void spawn_box(ecs* world, entity realm, const level_box* box) {
    MeshVertices vertices = { 0 };
    MeshIndicies indices = { 0 };
    MeshColors colors = { 0 };
    initialize_MeshVertices(&vertices, cube2_vertices_length);
    initialize_MeshIndicies(&indices, cube2_indicies_length);
    initialize_MeshColors(&colors, cube2_vertices_length);
    memcpy(indices.value, cube2_indicies, sizeof(cube2_indicies));
    for (int i = 0; i < vertices.length; i++) {
        vertices.value[i] = float3_multiply(cube2_vertices[i], box->size);
        colors.value[i] = (color) { box->shade, box->shade, box->shade, 0 };
    }
    const entity e = spawn_lit_mesh(world, realm, box->middle, vertices, indices, colors);     // it frees the arrays
    zox_setv(e, Rotation3D, quaternion_from_axis_angle((float3) { 0, 0, 1 }, box->tilt * degreesToRadians));
    zox_setv(e, Bounds3D, float3_scale(box->size, 0.5f));
    zox_add(e, SolidBox);
}

// a realm is being made: its sun and sky, and its level
void graybox_realm_event(iter* it) {
    zox_sys_world();
    const SkyPalette day = { { 150, 170, 190 }, { 200, 205, 210 } };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_sun(world, e, (color_rgb) { 230, 230, 230 });
        const entity game = zox_get_link(world, e, GameLink), sky = spawn_skybox(world, game, shader_skybox);
        initialize_game_sky(world, game, sky, day, day);     // its colours in the menus, and in play
        for (uint j = 0; j < sizeof(level) / sizeof(*level); j++) {
            spawn_box(world, e, &level[j]);
        }
    }
}

// a body in the middle of the level, made of capsules, with no terrain: the boxes hold it
static void spawn_walker(ecs* world, entity player, entity realm) {
    const entity e = spawn_character3_player(world, prefab_character3, player, realm, 0, zox_getv(realm, Seed),
        (float3) { 0, body_height, -5 }, quaternion_identity, "walker");
    zox_link(world, e, ClockLink, realm);       // a terrain's else: stopped when the game is paused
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

// the player's state changed: its body is made as it loads, then it plays
void graybox_player_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (state->value == zox_player_state_loading) {
            spawn_walker(world, e, zox_get_link(world, zox_get_parent(world, e), RealmLink));
            zox_setv(e, PlayerStateTarget, zox_player_state_play_trigger);
        }
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "graybox";
    zox_game_camera_mode = zox_camera_state_first_person;
    zox_vignette = 0;       // the menus' dark corners and grain
    zox_noise_strength = 0;
    add_touch_button(world, (TouchButton) { .click = { &button_event_jump }, .corner = float2_bottom_right, .graph = texture_graph_arrow });
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(graybox_realm_event, [none] realms.Realm, [none] core.Generating);
    zox_on_add(game_play_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);  // straight into a new realm
    zox_on_add(graybox_player_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
}

// It shows a gray room with a ramp up to a platform, a step and two crates
