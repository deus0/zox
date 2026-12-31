// builds: walls, a house and an arcade built by graphs, to walk round and in: wall.graph, house.graph, arcade.graph beside this one
//  bash bsh/build.sh builds --run
#define body_radius 0.3f    // metres
#define body_height 1.6f

static const struct { const char* name; float3 at; float turn; } builds[] = {
    { "wall", { 0, 0, 2 }, 0 }, { "house", { -9, 0, 8 }, 20 }, { "arcade", { 4, 0, 9 }, 0 },
};
static const char* const files[] = { "concrete", "grid", "wall", "house", "arcade" };

// a realm is being made: its sun and sky, a floor, and what's built on it
void builds_realm_event(iter* it) {
    zox_sys_world();
    const SkyPalette day = { { 150, 170, 190 }, { 200, 205, 210 } };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_day_sky(world, e, (color_rgb) { 230, 230, 230 }, day);
        spawn_solid_box(world, e, (float3) { 0, -0.5f, 6 }, (float3) { 40, 1, 40 }, quaternion_identity, (color) { 120, 124, 128, 0 });
        for (size_t j = 0; j < sizeof(builds) / sizeof(*builds); j++) {
            spawn_build(world, e, builds[j].name, builds[j].at, builder_rotation((float3) { 0, builds[j].turn, 0 }));
        }
    }
}

// the player's state changed: its body is made as it loads, then it plays
void builds_player_event(iter* it) {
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
    game_name = "builds";
    zox_game_camera_mode = zox_camera_state_first_person;
    // a game's own are in its res/graphs and are loaded by themselves
    for (size_t i = 0; i < sizeof(files) / sizeof(*files); i++) {
        char path[1100];
        snprintf(path, sizeof(path), "%s/sam/levels/builds/%s.graph", zox_repo_dir(), files[i]);
        load_nodegraph(world, 0, path);
    }
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(builds_realm_event, [none] realms.Realm, [none] core.Generating);
    zox_on_add(game_play_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);  // straight into a new realm
    zox_on_add(builds_player_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
}

// It shows a concrete wall with a doorway and a window, a house to go into behind it, and a row of arches with pipes over them
