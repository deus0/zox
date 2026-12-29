#include "allquests.c"
#ifdef zox_tests
#include "quest.c"
#include "tracker_text.c"
#include "collect.c"
#include "collect_saved.c"
#include "found_town.c"
#include "reward_drop.c"
#include "map_marker.c"
#include "givers_markers.c"
#include "marker_respawn.c"
#include "npc_quests.c"
#include "quest_log.c"
#include "tracker_back.c"
#include "quest_tooltip.c"

void zox_tsts_quests(ecs* world) {
    zox_tsts_quest(world);
    zox_tsts_quest_collect(world);
    zox_tst_add("quest_collect_saved", zox_tst_collect_saved_ready, zox_tst_collect_saved_check, 10);
    zox_tst_set_setup("quest_collect_saved", NULL, 1);
    zox_tsts_quest_found_town(world);
    zox_tsts_quest_reward_drop(world);
    zox_tsts_quest_log(world);
    zox_tst_add("quest_tracker_text", zox_tst_quest_tracker_text_ready, zox_tst_quest_tracker_text_check, 30);
    zox_tst_set_setup("quest_tracker_text", NULL, 1);
    zox_tst_add("quest_tracker_back", zox_tst_quest_tracker_back_ready, zox_tst_quest_tracker_back_check, 30);
    zox_tst_set_manual("quest_tracker_back");
    zox_tst_ui_set_app("quest_tracker_back");
    zox_tst_add("quest_tooltip_long", zox_tst_quest_tooltip_long_ready, zox_tst_quest_tooltip_long_check, 30);
    zox_tst_set_setup("quest_tooltip_long", NULL, 1);
    zox_tst_add("quest_tooltip_name", zox_tst_quest_tooltip_name_ready, zox_tst_quest_tooltip_name_check, 30);
    zox_tst_set_setup("quest_tooltip_name", NULL, 1);
    zox_tst_add("quest_givers_markers", zox_tst_quest_givers_markers_ready, zox_tst_quest_givers_markers_check, 10);
    zox_tst_set_setup("quest_givers_markers", NULL, 1);
    zox_tst_add("quest_marker", zox_tst_quest_marker_ready, zox_tst_quest_marker_check, 10);
    zox_tst_set_setup("quest_marker", NULL, 1);
    zox_tst_add("npc_quests", zox_tst_npc_quests_ready, zox_tst_npc_quests_check, 10);
    zox_tst_set_setup("npc_quests", NULL, 1);
    zox_tst_add("map_quest_marker", zox_tst_map_quest_marker_ready, zox_tst_map_quest_marker_check, 10);
    zox_tst_set_setup("map_quest_marker", NULL, 1);
}
#endif
