// a third of villagers give quests, picked by their seed (the same ones after a load), and every elder
static inline byte is_quest_giver(ecs* world, entity e) {
    return zox_has(e, Elder) ||
        (zox_has(e, Villager) && !zox_has(e, Merchant) && zox_has(e, Seed) && ((uint64_t) zox_getv(e, Seed) / 7) % 3 == 0);
}

// of quest dialogues, those of the quests an elder takes in (find quests: a town found) to the front, or all the others:
//  how many
static uint quest_dialogues_of(ecs* world, entity* trees, uint count, byte elder) {
    uint kept = 0;
    for (uint i = 0; i < count; i++) {
        const entity quest = zox_get_link(world, trees[i], QuestLink);
        if ((zox_valid(quest) && zox_has(quest, FindQuest)) == elder) {
            trees[kept++] = trees[i];
        }
    }
    return kept;
}

// Links a npc to a dialogue: a quest giver (is_quest_giver, tagged QuestGiver) one of the realm's quest dialogues and
//  that dialogue's quest to give (its QuestLink), a merchant what its realm's say (WareDialogue), the rest a greeting
void character_dialogue_system(iter* it) {
    zox_sys_on_begin();
    uint capacity = 256;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GenerateCharacter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GenerateCharacter, state);
        if (state->value != zox_dirty_active) {
            continue;
        }
        const entity realm = zox_get_link(world, e, RealmLink);
        byte is_give_quest = is_quest_giver(world, e);
        entity trees[capacity];
        uint length = 0;
        if (is_give_quest) {
            length = zox_get_children_by_id(world, realm, trees, capacity, zox_id(QuestDialogue));
            length = quest_dialogues_of(world, trees, length, zox_has(e, Elder));
            is_give_quest = length > 0;     // its realm has none for it: it greets
        }
        if (zox_has(e, Merchant)) {
            length = zox_get_children_by_id(world, realm, trees, capacity, zox_id(WareDialogue));
        }
        if (!is_give_quest && !length) {
            length = zox_get_children_by_id(world, realm, trees, capacity, zox_id(Greetings));
        }
        if (!length) {
            // a realm without any dialogues: its game gives none (zeland), its characters go without
            if (zox_get_child_by_id(world, realm, zox_id(Greetings)) || zox_get_child_by_id(world, realm, zox_id(QuestDialogue))) {
                zox_loge("No dialogue found on realm [%s]", zox_getn(realm));
            }
            continue;
        }
        const entity tree = trees[(uint64_t) zox_getv(e, Seed) % length];
        zox_link(world, e, Dialogue, tree);
        const entity quest = zox_get_link(world, tree, QuestLink);
        if (is_give_quest && zox_valid(quest)) {
            zox_add(e, QuestGiver);
            spawn_quest_giving(world, e, quest);
        }
    }
    zox_sys_on_end();
} zoxd_system(character_dialogue_system);
