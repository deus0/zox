#include "character.c"
#include "footsteps.c"
#include "swim.c"
#include "swim2.c"
#include "doorway.c"
#include "character_light.c"
#include "step_gap.c"
#include "save_home.c"
#include "model_seed.c"
#include "hit_sound_links.c"
#include "crouch_speed.c"
#include "jump.c"
#include "floats.c"
#include "character2.c"
#include "character2_flow.c"
#include "player_start.c"
#include "move_steer.c"
#include "player_respawn_bare.c"

void zox_tsts_characters(ecs* world) {
    zox_tsts_footsteps(world);
    zox_tsts_swim(world);
    zox_tst_add("swim2", zox_tst_maths_ready, zox_tst_swim2_check, 10);
    zox_tst_set_setup("swim2", NULL, 1);
    zox_tsts_doorway(world);
    zox_tsts_character_light(world);
    zox_tsts_step_gap(world);
    zox_tst_add("float_height", zox_tst_maths_ready, zox_tst_float_height_check, 10);
    zox_tst_set_setup("float_height", NULL, 1);
    zox_tst_set_manual("float_height");
    zox_tst_add("jump_asked", zox_tst_maths_ready, zox_tst_jump_asked_check, 10);
    zox_tst_set_setup("jump_asked", NULL, 1);
    zox_tst_add("jump_landed", zox_tst_maths_ready, zox_tst_jump_landed_check, 10);
    zox_tst_set_setup("jump_landed", NULL, 1);
    zox_tst_add("jump_no_time", zox_tst_maths_ready, zox_tst_jump_no_time_check, 10);
    zox_tst_set_setup("jump_no_time", NULL, 1);
    zox_tst_set_manual("jump_no_time");
    zox_tst_add("jump_strokes", zox_tst_maths_ready, zox_tst_jump_strokes_check, 10);
    zox_tst_set_setup("jump_strokes", NULL, 1);
    zox_tst_add("player_start", zox_tst_maths_ready, zox_tst_player_start_check, 10);
    zox_tst_set_setup("player_start", NULL, 1);
    zox_tst_add("player_streamer", zox_tst_maths_ready, zox_tst_player_streamer_check, 10);
    zox_tst_set_setup("player_streamer", NULL, 1);
    zox_tst_set_manual("player_streamer");
    zox_tst_add("character_home_save", zox_tst_character_home_save_ready, zox_tst_character_home_save_check, 30);
    zox_tst_set_setup("character_home_save", NULL, 1);
    zox_tst_add("character_model_seed", zox_tst_character_model_seed_ready, zox_tst_character_model_seed_check, 30);
    zox_tst_set_setup("character_model_seed", NULL, 1);
    zox_tst_add("hit_sound_links", zox_tst_hit_sound_links_ready, NULL, 10);
    zox_tst_set_setup("hit_sound_links", NULL, 1);
    zox_tst_add("crouch_speed", zox_tst_crouch_speed_ready, NULL, 10);
    zox_tst_set_setup("crouch_speed", NULL, 1);
    zox_tst_add("move_steer", zox_tst_maths_ready, zox_tst_move_steer_check, 10);
    zox_tst_set_setup("move_steer", NULL, 1);
    zox_tst_add("character2_circle", zox_tst_character2_circle_ready, zox_tst_character2_circle_check, 10);
    zox_tst_set_setup("character2_circle", NULL, 1);
    zox_tst_add("character2_flow", zox_tst_character2_flow_ready, zox_tst_character2_flow_check, 10);
    zox_tst_set_setup("character2_flow", NULL, 1);
    zox_tst_set_manual("character2_flow");
    zox_tst_add("player_respawn_bare", zox_tst_maths_ready, zox_tst_player_respawn_bare_check, 10);
    zox_tst_set_setup("player_respawn_bare", NULL, 1);
    zox_tst_set_manual("player_respawn_bare");
}
