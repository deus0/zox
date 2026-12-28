// tst: quest_marker, a quest giver made again shows the player's state of its quest, not a new one (sys/marker.c)
//  - a bare player with a character, a realm quest, a bare giver of it made as characters are (GenerateCharacter at its end),
//    marker_spawn_system run by hand
//  - none taken the marker is the yellow !, taken the gray ?, done the yellow ?, handed in none is made
//  - quest_givers_markers checks the markers already there follow the quest
static const char* zox_tst_qm_shows(ecs* world, entity giver, color* fill) {
    const entity marker = zox_get_link(world, giver, MarkerLink);
    const entity label = zox_valid(marker) ? zox_get_child_by_id_recursive(world, marker, zox_id(Text)) : 0;
    if (!zox_valid(label)) {
        return NULL;
    }
    *fill = zox_getv(label, FontFillColor);
    const TextData* text = zox_get(label, TextData);
    const char* texts[] = { quest_marker_available, quest_marker_doing, quest_marker_done };
    for (byte i = 0; i < 3; i++) {
        if (is_zext((TextData*) text, texts[i])) {
            return texts[i];
        }
    }
    return "other";
}

// a giver of the quest made as a character is, its marker spawned
static entity zox_tst_qm_giver(ecs* world, entity quest) {
    const entity giver = zox_new();
    zox_add(giver, Character);
    zox_setv(giver, GenerateCharacter, zox_dirty_end);
    spawn_quest_giving(world, giver, quest);
    zox_run(world, zox_id(marker_spawn_system));
    return giver;
}

static void zox_tst_qm_expect(ecs* world, entity giver, const char* text, color fill, const char* when) {
    color shown = color_black;
    const char* now = zox_tst_qm_shows(world, giver, &shown);
    zox_tst_check(text ? now == text : !now, "%s: the marker shows [%s], not [%s]", when, now ? now : "none", text ? text : "none");
    zox_tst_check(!text || color_equal(shown, fill), "%s: the marker's colour is wrong", when);
}

static void zox_tst_quest_marker_check(ecs* world) {
    const entity realm = zox_new();
    const entity quest = zox_tst_quest_realm_quest(world, realm, "marker quest");
    const entity player = zox_new(), character = zox_new();
    zox_set_link(world, player, CharacterLink, character);
    const entity last = zox_players[0];
    const byte playing = players_playing;
    zox_players[0] = player;
    players_playing = 1;
    zox_tst_qm_expect(world, zox_tst_qm_giver(world, quest), quest_marker_available, quest_marker_fill, "nothing taken");
    const entity taken = spawn_quest_doing(world, character, quest);
    zox_tst_qm_expect(world, zox_tst_qm_giver(world, quest), quest_marker_doing, quest_marker_doing_fill, "taken");
    zox_add(taken, QuestDone);
    zox_tst_qm_expect(world, zox_tst_qm_giver(world, quest), quest_marker_done, quest_marker_fill, "done");
    zox_add(taken, QuestHandedin);
    zox_tst_qm_expect(world, zox_tst_qm_giver(world, quest), NULL, quest_marker_fill, "handed in");
    zox_players[0] = last;
    players_playing = playing;
}

static byte zox_tst_quest_marker_ready(ecs* world) {
    (void) world;
    return 1;
}
