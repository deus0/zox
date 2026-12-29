#define zox_game_none 0             // no game, in the main menu (at boot, and after the_clean)
#define zox_game_boot 1             // once at boot, the first screen up: games spawn their menus (gam/*/eve), then none
#define zox_game_state_wait 3       // frames between transitions: the players' state machines see each state
#define zox_game_load_start 2
#define zox_game_load_fading 3
#define zox_game_load_faded 4
#define zox_game_load_begin 3
#define zox_game_loading_realm 5
#define zox_game_terrain_spawn 6
#define zox_game_loading_terrain 7
#define zox_game_load_end 8
#define zox_game_state_play_begin 8
#define zox_game_state_playing 9
#define zox_game_state_paused 10
#define zox_game_state_respawn_on_pause 11
#define zox_game_state_the_end 12
#define zox_game_state_the_clean 13
#define zox_game_state_saving 14     // leaving: its journals written first, the game whole and still (the end follows once all are)
#define zox_game_saving_retry_frames 30   // frames between tries of a save that failed (half a second at 60)
#define zox_game_saving_screen_time 0.5f   // seconds saving takes before its screen shows (a quick one never does)
#define zox_game_saving_time 30      // seconds saving may take before it says it failed (it never ends the game by itself)
// #define zox_game_state_end 12
#define zox_game_fade_time 1        // seconds dark before a load begins (game_state_system)
