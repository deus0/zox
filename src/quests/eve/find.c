// find quests (FindQuest): done by walking into a town, any (towns' InTown), or being in one as it's given; its elder
//  takes it in (sys/dialogue.c)
//  - done already, another town's entered: Dirty, its tracker names that town's elder
static void find_quest_in_town(ecs* world, entity character, entity user_quest) {
    if (zox_has(user_quest, QuestHandedin) || !zox_has(character, InTown)) {
        return;
    }
    zox_add(user_quest, QuestDone);
    zox_add(user_quest, Dirty);
}

void zox_event_quest_find(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_each_child(world, e, zox_id(FindQuest), quest) {
            find_quest_in_town(world, e, quest);
        }
    }
}

void zox_event_quest_find_given(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity character = zox_get_parent(world, e);
        if (zox_valid(character)) {
            find_quest_in_town(world, character, e);
        }
    }
}
