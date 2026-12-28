// tst: npc_quests, a villager is given a quest dialogue to give or a greeting, by its seed (sys/dialogue.c)
//  - a bare realm with two quest dialogues, a find quest's dialogue and a greeting, bare villagers and elders made as
//    characters are (GenerateCharacter active), character_dialogue_system run by hand
//  - a giver (its seed picks, a third of villagers) is a QuestGiver holding the quest its dialogue gives; the others
//    are given the greeting and no quest; the seeds pick between the realm's quest dialogues, so not all give the same
//  - an elder gives its find quest's dialogue only; a realm with no quest dialogue greets whoever would give
static entity zox_tst_nq_dialogue(ecs* world, entity realm, entity tag, entity quest) {
    const entity tree = zox_new();
    zox_add_id(tree, tag);
    if (quest) {
        zox_set_link(world, tree, QuestLink, quest);
    }
    zox_set_parent(world, tree, realm);
    return tree;
}

static entity zox_tst_nq_npc(ecs* world, entity realm, entity kind, uint seed) {
    const entity npc = zox_new();
    zox_add(npc, Character);
    zox_add_id(npc, kind);
    zox_setv(npc, Seed, seed);
    zox_set_link(world, npc, RealmLink, realm);
    zox_setv(npc, GenerateCharacter, zox_dirty_active);
    return npc;
}

static void zox_tst_npc_quests_check(ecs* world) {
    const entity realm = zox_new();
    const entity quests[2] = { zox_tst_quest_realm_quest(world, realm, "first"), zox_tst_quest_realm_quest(world, realm, "second") };
    const entity find = zox_tst_quest_realm_quest(world, realm, "find");
    zox_add(find, FindQuest);
    zox_tst_nq_dialogue(world, realm, zox_id(QuestDialogue), quests[0]);
    zox_tst_nq_dialogue(world, realm, zox_id(QuestDialogue), quests[1]);
    const entity elder_tree = zox_tst_nq_dialogue(world, realm, zox_id(QuestDialogue), find);
    const entity greeting = zox_tst_nq_dialogue(world, realm, zox_id(Greetings), 0);
    // seeds under 7 divide to 0: givers, seeds from 7 to 13 divide to 1: greeted
    const entity first = zox_tst_nq_npc(world, realm, zox_id(Villager), 0), second = zox_tst_nq_npc(world, realm, zox_id(Villager), 1);
    const entity greeted = zox_tst_nq_npc(world, realm, zox_id(Villager), 7), elder = zox_tst_nq_npc(world, realm, zox_id(Elder), 3);
    // a realm with no quest dialogue: whoever would give greets
    const entity bare = zox_new();
    zox_tst_nq_dialogue(world, bare, zox_id(Greetings), 0);
    const entity would = zox_tst_nq_npc(world, bare, zox_id(Villager), 0);
    zox_run(world, zox_id(character_dialogue_system));
    zox_tst_check(zox_has(first, QuestGiver) && zox_has(second, QuestGiver), "villagers of givers' seeds don't give quests");
    const entity one = zox_get_child_by_id(world, first, zox_id(QuestGiving)), two = zox_get_child_by_id(world, second, zox_id(QuestGiving));
    zox_tst_check(one && two && zox_get_prefab(world, one) == zox_get_link(world, zox_get_link(world, first, Dialogue), QuestLink) &&
        zox_get_prefab(world, two) == zox_get_link(world, zox_get_link(world, second, Dialogue), QuestLink),
        "a giver doesn't hold the quest its dialogue gives");
    zox_tst_check(zox_get_prefab(world, one) != zox_get_prefab(world, two), "villagers of different seeds give the same quest");
    zox_tst_check(!zox_has(greeted, QuestGiver) && zox_get_link(world, greeted, Dialogue) == greeting &&
        !zox_get_child_by_id(world, greeted, zox_id(QuestGiving)), "a villager of another seed isn't greeting alone");
    zox_tst_check(zox_has(elder, QuestGiver) && zox_get_link(world, elder, Dialogue) == elder_tree,
        "an elder isn't given its find quest's dialogue");
    zox_tst_check(!zox_has(would, QuestGiver) && zox_valid(zox_get_link(world, would, Dialogue)), "with no quest dialogue it doesn't greet");
}

static byte zox_tst_npc_quests_ready(ecs* world) {
    (void) world;
    return 1;
}
