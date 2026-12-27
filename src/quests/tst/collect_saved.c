// tst: quest_collect_saved, a collect quest half done is the same after its character's journal is written and read back
//  - quest_collect's realm (its quest and cookie named, so a journal finds them) and character, saved: 3 cookies, the
//    quest given and tracked
//  - unloaded and loaded: it counts 3 again, not done, and it's still the tracked one; a cookie picked up counts on from it
//  - with 5 it's done, and done still after another load
//  - run: bash bsh/tst.sh quest_collect_saved
static byte zox_tst_collect_saved_ready(ecs* world) {
    (void) world;
    return 1;
}

// out to its journal and back: its quest, 0 if it didn't come back
static entity zox_tst_collect_reload(ecs* world, const char* path, entity* character) {
    zox_run(world, zox_id(save_identify_system));
    zox_tst_check(save_journal_unload(world, *character), "the character couldn't save");
    *character = save_journal_load(world, path);
    return zox_valid(*character) ? get_user_quest(world, *character, zox_tst_collect_quest) : 0;
}

// a stack of the realm's cookies the character has
static entity zox_tst_collect_stack(ecs* world, entity character, byte count) {
    const entity stack = spawn_user_item(world, character, zox_tst_collect_cookie);
    zox_setv(stack, Quantity, count);
    zox_add(stack, QuantityDirty);
    return stack;
}

static void zox_tst_collect_saved_check(ecs* world) {
    const char* path = zox_tst_path("collect.zox");
    zox_tst_collect_spawn(world);
    zox_set_persistent_name(world, zox_get_parent(world, zox_tst_collect_quest), "collect_saved_realm");
    zox_set_persistent_name(world, zox_tst_collect_quest, "cookie collector");
    zox_set_persistent_name(world, zox_tst_collect_cookie, "cookies");
    entity character = zox_new();
    zox_add(character, Saver);
    assign_entity_id(world, character);
    entity quest = spawn_quest_doing(world, character, zox_tst_collect_quest);
    track_quest(world, character, quest);
    zox_tst_collect_stack(world, character, 3);
    remove(path);
    zox_tst_check(save_journal_bind(world, character, path), "couldn't start the journal");
    for (byte count = 3; count <= 5; count += 2) {
        quest = zox_tst_collect_reload(world, path, &character);
        zox_tst_check(zox_valid(quest), "the quest didn't come back");
        if (!zox_valid(quest)) {
            break;
        }
        zox_tst_check(count_user_items(world, character, zox_tst_collect_cookie) == count, "[%i] cookies came back, not [%i]",
            count_user_items(world, character, zox_tst_collect_cookie), count);
        zox_tst_check(zox_getv(quest, QuestValue) == count, "the quest came back at [%i], not [%i]", zox_getv(quest, QuestValue), count);
        zox_tst_check(zox_has(quest, QuestDoing) && zox_has(quest, QuestDone) == (count == 5), "the quest came back%s done",
            count == 5 ? " not" : "");
        zox_tst_check(zox_get_link(world, character, QuestTracked) == quest, "the quest came back untracked");
        if (count == 3) {
            zox_tst_collect_stack(world, character, 2);
            zox_tst_check(zox_getv(quest, QuestValue) == 5 && zox_has(quest, QuestDone), "2 cookies more, the quest counts [%i] of 5",
                zox_getv(quest, QuestValue));
        }
    }
    if (zox_valid(character)) {
        zox_delete(character);
    }
    remove(path);
}
