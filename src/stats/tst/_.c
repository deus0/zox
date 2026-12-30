#include "realm_stats.c"
#include "regen.c"
#include "experience.c"
#include "healthbar.c"
#include "healthbar_once.c"
#include "levels_raise.c"
#include "name_label.c"
#include "raise_threads.c"
#include "text.c"
#include "npc_stats.c"
#include "death_falls.c"
#include "statbar_bounds.c"
#include "healthbar_bounds.c"

static byte zox_tst_stat_state_ready(ecs* world) {
    const entity stat = zox_new();
    zox_setv(stat, StatValue, 5.5f);
    zox_setv(stat, StatValueMax, 10);
    zox_tst_check(!change_stat_state(world, stat, -0.25f) && zox_getv(stat, StatValue) == 5.25f,
        "a fractional change altered the whole value or was lost");
    zox_tst_check(change_stat_state(world, stat, -20) && zox_getv(stat, StatValue) == 0,
        "damage did not clamp at zero");
    zox_tst_check(change_stat_state(world, stat, 20) && zox_getv(stat, StatValue) == 10,
        "healing did not clamp at the resource maximum");
    return 1;
}

void zox_tsts_stats(ecs* world) {
    zox_tst_add("stat_state", zox_tst_stat_state_ready, NULL, 10);
    zox_tst_set_setup("stat_state", NULL, 1);
    zox_tst_add("healthbar_style", zox_tst_healthbar_ready, zox_tst_healthbar_check, 10);
    zox_tst_set_setup("healthbar_style", NULL, 1);
    zox_tst_add("levels_raise", zox_tst_levels_raise_ready, NULL, 10);
    zox_tst_set_setup("levels_raise", NULL, 1);
    zox_tst_add("name_label_level", zox_tst_name_label_ready, NULL, 10);
    zox_tst_set_setup("name_label_level", NULL, 1);
    zox_tst_set_manual("name_label_level");
    zox_tst_add("npc_stats", zox_tst_npc_stats_ready, NULL, 10);
    zox_tst_set_setup("npc_stats", NULL, 1);
    zox_tst_add("death_falls", zox_tst_death_falls_ready, NULL, 10);
    zox_tst_set_setup("death_falls", NULL, 1);
    zox_tst_set_manual("death_falls");
    zox_tst_add("statbar_bounds", zox_tst_assume_ready, zox_tst_statbar_bounds_check, 10);
    zox_tst_set_setup("statbar_bounds", NULL, 1);
    zox_tst_set_manual("statbar_bounds");
    zox_tst_add("healthbar_once", zox_tst_healthbar_once_ready, zox_tst_healthbar_once_check, 10);
    zox_tst_set_setup("healthbar_once", NULL, 1);
    zox_tst_set_manual("healthbar_once");
    zox_tst_add("healthbar_bounds", zox_tst_healthbar_bounds_ready, zox_tst_healthbar_bounds_check, 60);
    zox_tst_set_app("healthbar_bounds");
    zox_tst_set_setup("healthbar_bounds", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_manual("healthbar_bounds");
    zox_tst_add("levels_raise_threads", zox_tst_levels_raise_threads_ready, zox_tst_levels_raise_threads_check, 30);
    zox_tst_set_setup("levels_raise_threads", NULL, 1);
    zox_tst_set_manual("levels_raise_threads");
    zox_tst_add("stat_text", zox_tst_stat_text_ready, zox_tst_stat_text_check, 10);
    zox_tst_set_setup("stat_text", NULL, 1);
    zox_tst_add("sleep_regen", zox_tst_sleep_regen_ready, zox_tst_sleep_regen_check, 30);
    zox_tst_set_setup("sleep_regen", zox_tst_world_setup, 1);
    zox_tst_add("kill_experience", zox_tst_kill_experience_ready, zox_tst_kill_experience_check, 30);
    zox_tst_set_setup("kill_experience", zox_tst_world_setup, 1);
}
