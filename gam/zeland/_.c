// Game Directory
// zeland: walks a poly terrain (doc/plans/poly_terrains.md), no voxels; a capsule character on the island, an orbit camera
#include "eve/_.c"
#include "dbg/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void game_sky_screen_ready_event(iter* it) {
    if (!zox_is_players) {
        return;
    }
    zox_sys_world();
    const SkyPalette menu = { { 120, 170, 220 }, { 200, 220, 235 } };
    const SkyPalette playing = { { 110, 165, 225 }, { 215, 230, 240 } };
    for (int i = 0; i < it->count; i++) {
        const entity game = zox_get_child_by_id(world, it->entities[i], zox_id(Game));
        if (game && !zox_get_link(world, game, Skybox)) {
            const entity sky = spawn_skybox(world, game, shader_skybox);
            initialize_game_sky(world, game, sky, menu, playing);
        }
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "zeland";
    zox_game_type = zox_game_mode_poly;
    capsule_front_shade = 1;    // its character has a face to show which way it's turned
    zox_game_camera_mode = zox_camera_state_third_person;
    // a quarter of the usual land till it's in chunks (doc/todo/zeland.md), so it can be full of trees and rocks
    poly_terrain_cells = (int2) { 128, 128 };
    poly_terrain_size = (float2) { 256, 256 };
    // its look, after A Short Hike: olive greens in warm light, darks never black, big flat pixels (5 of 1080p's) with no
    //  grain over them nor dark corners; its player's to change (Video tab)
    zox_color_grading = 1;
    zox_pixelation = 1;
    zox_noise_strength = 0;
    zox_vignette = 0;
    if (zox_valid(prefab_camera_game)) {
        camera_set_grading(world, prefab_camera_game, 1, 0.02f, 0.93f, 1.2f, 0.9f);
        zox_setv(prefab_camera_game, CameraPixelRows, 216);
    }
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(game_sky_screen_ready_event, [none] apps.ScreenReady);
    zox_events_zeland(world);
    zox_debug_zeland(world);
#ifdef zox_tests
    zox_tsts_zeland(world);
#endif
}
