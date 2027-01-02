#include "filter.c"

void zox_systems_quests_ui(ecs* world) {
    zox_system_1(quest_log_filter_system, zoxp_spawn, [none] QuestsDirty);
}
