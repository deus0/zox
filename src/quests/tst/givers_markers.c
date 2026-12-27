// tst: quest_givers_markers, villagers offering the same quest all show their taker's state of it
//  - bare: a realm quest, two npcs giving it and one giving another, a marker with a text each
//  - taken from one, both markers turn to the gray ?; done, both yellow; the other quest's stays !
//  - handed in, both are on their way out (DestroyInTime)
static entity zox_tst_gm_marker(ecs* world, entity quest) {
    const entity npc = zox_new(), marker = zox_new(), text = zox_new();
    spawn_quest_giving(world, npc, quest);
    zox_add(text, Text);
    zox_set(text, TextData, { 0 });
    zox_setv(text, FontFillColor, quest_marker_fill);
    zox_set_parent(world, text, marker);
    zox_link(world, npc, MarkerLink, marker);
    set_quest_marker(world, marker, 0);
    return marker;
}

static byte zox_tst_gm_shows(ecs* world, entity marker, const char* text, color fill) {
    const entity label = zox_get_child_by_id(world, marker, zox_id(Text));
    return is_zext((TextData*) zox_get(label, TextData), text) && color_equal(zox_getv(label, FontFillColor), fill);
}

static byte zox_tst_quest_givers_markers_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_quest_givers_markers_check(ecs* world) {
    const entity realm = zox_new();
    const entity quest = zox_tst_quest_realm_quest(world, realm, "shared"), other = zox_tst_quest_realm_quest(world, realm, "other");
    const entity markers[] = { zox_tst_gm_marker(world, quest), zox_tst_gm_marker(world, quest) }, apart = zox_tst_gm_marker(world, other);
    const entity taken = spawn_quest_doing(world, zox_new(), quest);
    zox_add(taken, Dirty);
    for (int i = 0; i < 2; i++) {
        zox_tst_check(zox_tst_gm_shows(world, markers[i], quest_marker_doing, quest_marker_doing_fill), "taken, giver [%i] isn't gray", i);
    }
    zox_add(taken, QuestDone);
    zox_add(taken, Dirty);
    for (int i = 0; i < 2; i++) {
        zox_tst_check(zox_tst_gm_shows(world, markers[i], quest_marker_done, quest_marker_fill), "done, giver [%i] isn't yellow", i);
    }
    zox_tst_check(zox_tst_gm_shows(world, apart, quest_marker_available, quest_marker_fill), "another quest's giver changed");
    zox_add(taken, QuestHandedin);
    for (int i = 0; i < 2; i++) {
        zox_tst_check(zox_has(markers[i], DestroyInTime), "handed in, giver [%i] keeps its marker", i);
    }
    zox_tst_check(!zox_has(apart, DestroyInTime), "another quest's giver lost its marker");
}
