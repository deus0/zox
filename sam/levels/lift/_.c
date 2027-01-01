// lift: a level where a box carries a walker up to a ledge. A solid box that moves is met where it is each frame, the walker starts on it
//  bash bsh/build.sh lift --run
#define body_radius 0.25f   // metres
#define body_height 1.6f

zoxc_float(Phase);          // seconds a lift has been going
zox_tag(Lift);

typedef struct {
    float3 middle, size;    // metres
    byte shade, lift;       // a lift is moved by lift_system
} sample_box;

static const sample_box level[] = {
    { { 0, -0.5f, 0 }, { 24, 1, 24 }, 150, 0 },     // the floor, its top at 0
    { { 0, 1.25f, 7 }, { 8, 2.5f, 6 }, 130, 0 },    // a ledge, its top 2.5 up
    { { 0, 0.1f, 1 }, { 3, 0.2f, 3 }, 210, 1 },     // the lift
};

// the lift goes up and down over 8 seconds, the walker standing on it is pushed up by its top
void lift_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    init_delta_time();
    zox_sys_out(Phase);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Phase, phase);
        zox_sys_o(Position3D, position);
        phase->value += delta_time;
        position->value.y = 0.1f + 1.25f * (1 - cosf(phase->value * (float) M_PI / 4));      // 0.1 to 2.6
    }
    zox_sys_on_end();
} zoxd_system(lift_system);

static void add_lift(ecs* world, entity box) {
    zox_add(box, Lift);
    zox_setv(box, Phase, 0);
}

// a realm is being made: its sun and sky, and its level
void lift_realm_event(iter* it) {
    zox_sys_world();
    const SkyPalette day = { { 150, 170, 190 }, { 200, 205, 210 } };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_day_sky(world, e, (color_rgb) { 230, 230, 230 }, day);
        for (uint j = 0; j < sizeof(level) / sizeof(*level); j++) {
            const sample_box* box = &level[j];
            const entity solid = spawn_solid_box(world, e, box->middle, box->size, quaternion_identity, (color) { box->shade, box->shade, box->shade, 0 });
            if (box->lift) {
                add_lift(world, solid);
            }
        }
    }
}

// the player's state changed: its body is made as it loads, then it plays
void lift_player_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (state->value == zox_player_state_loading) {
            spawn_capsule_walker(world, e, zox_get_link(world, zox_get_parent(world, e), RealmLink), 0, (float3) { 0, body_height, 1 },
                body_radius, body_height, (color_rgb) { 235, 130, 70 }, 0);
            zox_setv(e, PlayerStateTarget, zox_player_state_play_trigger);
        }
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "lift";
    zoxd_float(Phase);
    zoxd_tag(Lift);
    zox_game_camera_mode = zox_camera_state_third_person;
    orbit_distance = 3.5f;      // metres, nearer than the usual
    zox_system(lift_system, zoxp_update, [out] zoxgame.Phase, [out] transforms3.Position3D, [none] zoxgame.Lift);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(lift_realm_event, [none] realms.Realm, [none] core.Generating);
    zox_on_add(game_play_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);  // straight into a new realm
    zox_on_add(lift_player_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
}

// It shows a gray room with a ledge 2.5 up and a lift that rises and falls with the walker on it, who can step off onto the ledge at the top
