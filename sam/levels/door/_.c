// door: a level where a door lifts while someone stands on the pad under it. A solid box that moves is met where it is
//  bash bsh/build.sh door --run
#define body_radius 0.25f   // metres
#define body_height 1.6f

zox_tag(Door);

typedef struct {
    float3 middle, size;    // metres
    byte shade, door;
} sample_box;

static const float3 pad = { 0, 0.03f, 2 };      // a thin box to step onto, out of both sides of the doorway
static const sample_box level[] = {
    { { 0, -0.5f, 0 }, { 24, 1, 24 }, 150, 0 },     // the floor, its top at 0
    { { -3.5f, 1.5f, 2 }, { 4, 3, 0.5f }, 110, 0 }, { { 3.5f, 1.5f, 2 }, { 4, 3, 0.5f }, 110, 0 },    // a wall with a gap
    { { 0, 1.5f, 2 }, { 3, 3, 0.5f }, 200, 1 },     // the door in the gap
    { pad, { 2, 0.06f, 6 }, 230, 0 },
};

// the door goes up out of the gap at 3 metres a second while a body is over the pad, and back down when none is. An each query
// finds the bodies (the player's character) from inside a system
void door_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    init_delta_time();
    zox_sys_out(Position3D);
    float target = 1.5f;
    zox_each_begin(PlayerCharacter);
    const float3 at = zox_getv(e, Position3D);
    target = fabsf(at.x - pad.x) < 1 && fabsf(at.z - pad.z) < 3 ? 4.6f : target;
    zox_each_end();
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Position3D, position);
        const float step = 3 * delta_time;
        position->value.y += fminf(step, fmaxf(-step, target - position->value.y));
    }
    zox_sys_on_end();
} zoxd_system(door_system);

// a realm is being made: its sun and sky, and its level
void door_realm_event(iter* it) {
    zox_sys_world();
    const SkyPalette day = { { 150, 170, 190 }, { 200, 205, 210 } };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_day_sky(world, e, (color_rgb) { 230, 230, 230 }, day);
        for (uint j = 0; j < sizeof(level) / sizeof(*level); j++) {
            const sample_box* box = &level[j];
            const entity solid = spawn_solid_box(world, e, box->middle, box->size, quaternion_identity, (color) { box->shade, box->shade, box->shade, 0 });
            if (box->door) {
                zox_add(solid, Door);
            }
        }
    }
}

// the player's state changed: its body is made as it loads, then it plays
void door_player_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (state->value == zox_player_state_loading) {
            spawn_capsule_walker(world, e, zox_get_link(world, zox_get_parent(world, e), RealmLink), 0, (float3) { 0, body_height, -5 },
                body_radius, body_height, (color_rgb) { 235, 130, 70 }, 0);
            zox_setv(e, PlayerStateTarget, zox_player_state_play_trigger);
        }
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "door";
    zoxd_tag(Door);
    zox_game_camera_mode = zox_camera_state_third_person;
    orbit_distance = 3.5f;      // metres, nearer than the usual
    zox_system_1(door_system, zoxp_update, [out] transforms3.Position3D, [none] zoxgame.Door);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(door_realm_event, [none] realms.Realm, [none] core.Generating);
    zox_on_add(game_play_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);  // straight into a new realm
    zox_on_add(door_player_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
}

// It shows a gray room with a wall across it and a door in the wall. Standing on the pad that goes through it lifts the door, stepping off lets it down
