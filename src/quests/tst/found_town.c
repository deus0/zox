// tst: quest_found_town, the starting quest: talk to a villager in a town and it's done, handed in, 3 cookies
//  - bare: a realm with a cookie and the find quest (FindQuest, 3 cookies for its reward), a town, a terrain, a character
//      with an inventory and a player's canvas with a quest tracker
//  - tracked from the start, the tracker says to talk to a villager, no ???
//  - a dialogue started (spawn_process_dialogue) with a villager outside a town, or a critter in one, doesn't finish it
//  - with a villager inside one it's done and handed in, the character has 3 cookies
//  - run: bash bsh/tst.sh quest_found_town
static entity zox_tst_found_quest, zox_tst_found_cookie, zox_tst_found_character, zox_tst_found_terrain, zox_tst_found_town;
static entity zox_tst_found_talk;
static byte zox_tst_found_outside_done;
static char zox_tst_found_tracker[128];

// the character starts to talk to someone standing at x (the town's middle is at 100)
static void zox_tst_found_talk_to(ecs* world, float x, byte villager) {
    const entity npc = zox_new();
    zox_set_link(world, npc, TerrainLink, zox_tst_found_terrain);
    if (villager) {
        zox_add(npc, Villager);
    }
    zox_setv(npc, Position3D, ((float3) { x, 0, 100.5f }));
    zox_tst_found_talk = spawn_process_dialogue(world, prefab_process_dialogue, zox_new(), zox_tst_found_character, npc);
}

static byte zox_tst_quest_found_town_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (step == 0) {
        const entity realm = zox_new();
        zox_tst_found_cookie = zox_tst_collect_item(world, realm, "cookie");
        const entity quest = zox_tst_quest_realm_quest(world, realm, "find a town");
        zox_add(quest, FindQuest);
        zox_link(world, quest, QuestRewardLink, zox_tst_found_cookie);
        zox_setv(quest, QuestRewardCount, 3);
        zox_tst_found_terrain = zox_new();
        zox_setv(zox_tst_found_terrain, BlockScale, 1);
        zox_tst_found_town = zox_new();
        zox_add(zox_tst_found_town, Town);
        zox_setv(zox_tst_found_town, BlockPosition2, ((int2) { 100, 100 }));
        zox_setv(zox_tst_found_town, TownSize, ((byte2) { 20, 20 }));
        zox_tst_found_character = zox_tst_collect_spawn_character(world, realm);
        zox_tst_found_quest = spawn_quest_doing(world, zox_tst_found_character, quest);
        track_quest(world, zox_tst_found_character, zox_tst_found_quest);
    } else if (step == 1) {
        char* shown = get_zext_text(zox_get(zox_tst_collect_tracker, TextData));
        snprintf(zox_tst_found_tracker, sizeof(zox_tst_found_tracker), "%s", shown ? shown : "");
        free(shown);
        zox_tst_found_talk_to(world, 5000, 1);
    } else if (step < 4) {
        // the dialogue at its first node: it started a merge ago, so what answers that has
        zox_tst_waiting = "the dialogue at its first node";
        if (!zox_get_link(world, zox_tst_found_talk, CurrentNodeLink) || zox_getv(zox_tst_found_talk, NodeBegin)) {
            return 0;
        }
        if (step == 2) {
            zox_tst_found_talk_to(world, 100.5f, 0);    // a critter in the town
        } else {
            zox_tst_found_outside_done = zox_has(zox_tst_found_quest, QuestDone);
            zox_tst_found_talk_to(world, 100.5f, 1);
        }
    } else {
        zox_tst_waiting = "the quest handed in and rewarded";
        return zox_has(zox_tst_found_quest, QuestRewarded);
    }
    step++;
    return 0;
}

static void zox_tst_quest_found_town_check(ecs* world) {
    zox_tst_check(strstr(zox_tst_found_tracker, "Talk to a villager") && !strstr(zox_tst_found_tracker, "???"),
        "the tracker shows [%s]", zox_tst_found_tracker);
    zox_tst_check(!zox_tst_found_outside_done, "talking to a villager outside a town, or a critter in one, finished it");
    zox_tst_check(zox_has(zox_tst_found_quest, QuestDone) && zox_has(zox_tst_found_quest, QuestHandedin),
        "talking to a villager in a town didn't finish and hand it in");
    const uint cookies = count_user_items(world, zox_tst_found_character, zox_tst_found_cookie);
    zox_tst_check(cookies == 3, "[%u] cookies after, not 3", cookies);
}

void zox_tsts_quest_found_town(ecs* world) {
    zox_tst_add("quest_found_town", zox_tst_quest_found_town_ready, zox_tst_quest_found_town_check, 10);
    zox_tst_set_setup("quest_found_town", NULL, 1);
}
