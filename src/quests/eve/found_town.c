// the find quest (FindQuest): a dialogue starts, and who's talked to is a villager in a town, wherever the character stands

// a villager (humanoid, not a critter or slime) standing inside a town's walls
static inline byte is_villager_in_town(ecs* world, entity npc) {
    if (!zox_valid(npc) || !zox_has(npc, Villager) || !zox_has(npc, Position3D)) {
        return 0;
    }
    const entity terrain = zox_get_link(world, npc, TerrainLink);
    if (!zox_valid(terrain) || !zox_has(terrain, BlockScale)) {
        return 0;
    }
    const float scale = zox_getv(terrain, BlockScale);
    const float3 position = zox_getv(npc, Position3D);
    return town_at(world, (int2) { (int) floorf(position.x / scale), (int) floorf(position.z / scale) }) != 0;
}

// a character's find quests are done and handed in, rewarded, its log says so
static void find_quests_done(ecs* world, entity character) {
    entity_array_d* quests = zox_children_collect(world, character, zox_id(FindQuest));
    for (size_t i = 0; i < quests->size; i++) {
        const entity user_quest = quests->data[i];
        if (!zox_has(user_quest, Quest) || zox_has(user_quest, QuestHandedin)) {
            continue;
        }
        zox_add(user_quest, QuestDone);
        zox_add(user_quest, Dirty);
        request_quest_handin(world, character, user_quest);
        request_quest_reward(world, character, user_quest);
    }
    dispose_entity_array_d(quests);
}

void quest_found_town_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity character = get_speaker_a(world, e);
        if (zox_valid(character) && is_villager_in_town(world, get_speaker_b(world, e))) {
            find_quests_done(world, character);
        }
    }
}
