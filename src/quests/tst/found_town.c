// tst: quest_found_town, the starting quest: walk into a town and it's done, its elder takes it in for 3 cookies
//  - bare: a realm with a cookie and the find quest (FindQuest, 3 cookies for its reward) and its dialogue, a town, a
//      terrain, a player's character out of town with an inventory and a canvas with a quest tracker
//  - tracked from the start: not done, the tracker says to walk into a town
//  - walked in (towns' InTown): done, not handed in, the tracker says who to talk to in which town; one given in a town
//      is done at once
//  - its dialogue talked through: handed in, the character has 3 cookies
//  - run: bash bsh/tst.sh quest_found_town
static entity zox_tst_found_quest, zox_tst_found_cookie, zox_tst_found_character;
static byte zox_tst_found_early, zox_tst_found_given_done;
static char zox_tst_found_trackers[2][128];

static void zox_tst_found_track(ecs* world, int index) {
    char* shown = get_zext_text(zox_get(zox_tst_collect_tracker, TextData));
    snprintf(zox_tst_found_trackers[index], sizeof(zox_tst_found_trackers[index]), "%s", shown ? shown : "");
    free(shown);
}

static byte zox_tst_quest_found_town_ready(ecs* world) {
    static int step;
    static entity realm_quest;
    zox_tst_progress(step);
    if (step == 0) {
        if (!zox_valid(prefab_node)) {
            return 0;
        }
        const entity realm = zox_new();
        zox_setv(realm, Seed, 666);     // its towns' songs are made from it
        zox_tst_found_cookie = zox_tst_collect_item(world, realm, "cookie");
        realm_quest = zox_tst_quest_realm_quest(world, realm, "find a town");
        zox_add(realm_quest, FindQuest);
        zox_link(world, realm_quest, QuestRewardLink, zox_tst_found_cookie);
        zox_setv(realm_quest, QuestRewardCount, 3);
        const entity terrain = zox_new();
        zox_setv(terrain, BlockScale, 1);
        const entity town = zox_new();
        zox_add(town, Town);
        set_ZoxName(world, town, "kella");
        zox_setv(town, BlockPosition2, ((int2) { 100, 100 }));
        zox_setv(town, TownSize, ((byte2) { 20, 20 }));
        zox_tst_found_character = zox_tst_collect_spawn_character(world, realm);
        zox_add(zox_tst_found_character, PlayerCharacter);
        zox_set_link(world, zox_tst_found_character, TerrainLink, terrain);
        zox_setv(zox_tst_found_character, Position3D, ((float3) { 50, 0, 50 }));
        zox_tst_found_quest = spawn_quest_doing(world, zox_tst_found_character, realm_quest);
        track_quest(world, zox_tst_found_character, zox_tst_found_quest);
        zox_tst_choice_npc = zox_new();
        zox_link(world, zox_tst_choice_npc, Dialogue, spawn_quest_dialogue(world, realm, realm_quest, zox_tst_choice_lines));
    } else if (step == 1) {
        zox_tst_found_early = zox_has(zox_tst_found_quest, QuestDone);
        zox_tst_found_track(world, 0);
        zox_setv(zox_tst_found_character, Position3D, ((float3) { 100.5f, 0, 100.5f }));
    } else if (step == 2) {
        zox_tst_waiting = "the character in the town";
        if (!zox_has(zox_tst_found_character, InTown)) {
            return 0;
        }
    } else if (step == 3) {
        zox_tst_found_track(world, 1);
        zox_tst_found_early |= zox_has(zox_tst_found_quest, QuestHandedin);
        const entity given = spawn_quest_doing(world, zox_tst_found_character, realm_quest);
        zox_tst_found_given_done = zox_has(given, QuestDone);
        zox_delete(given);
        zox_tst_collect_character = zox_tst_found_character;
        zox_tst_choice_begin(world);
    } else {
        zox_tst_waiting = "the elder's talk to its bye";
        return zox_tst_choice_talk(world, "bye") && zox_has(zox_tst_found_quest, QuestRewarded);
    }
    step++;
    return 0;
}

static void zox_tst_quest_found_town_check(ecs* world) {
    zox_tst_check(strstr(zox_tst_found_trackers[0], "Walk into a town"), "the tracker shows [%s] at the start",
        zox_tst_found_trackers[0]);
    zox_tst_check(!zox_tst_found_early, "done out of a town, or handed in with no one told");
    zox_tst_check(strstr(zox_tst_found_trackers[1], "elder") && strstr(zox_tst_found_trackers[1], "[Kella]"),
        "the tracker shows [%s] in the town", zox_tst_found_trackers[1]);
    zox_tst_check(zox_tst_found_given_done, "one given in a town isn't done");
    zox_tst_check(zox_has(zox_tst_found_quest, QuestDone) && zox_has(zox_tst_found_quest, QuestHandedin),
        "its dialogue didn't hand it in");
    const uint cookies = count_user_items(world, zox_tst_found_character, zox_tst_found_cookie);
    zox_tst_check(cookies == 3, "[%u] cookies after, not 3", cookies);
}

void zox_tsts_quest_found_town(ecs* world) {
    zox_tst_add("quest_found_town", zox_tst_quest_found_town_ready, zox_tst_quest_found_town_check, 10);
    zox_tst_set_setup("quest_found_town", NULL, 1);
}
