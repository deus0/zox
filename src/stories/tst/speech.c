// tst: story_speech, a dialogue told on a terminal: a bare process linked to one says its line there as "Name: line" and goes on by
//  itself, a line with answers offers them numbered and waits, the one picked is the process's next. Linked to none it says nothing
//  - run: bash bsh/tst.sh story_speech --module stories

static entity zox_tst_story_process(ecs* world, entity terminal, entity npc, entity line) {
    const entity process = zox_new();
    zox_link(world, process, SpeakerLinks, terminal);
    zox_link(world, process, SpeakerLinks, npc);
    zox_link(world, process, CurrentNodeLink, line);
    zox_setv(process, NodeEnd, 0);
    zox_add(process, DialogueProcess);
    zox_add(process, NodeRun);
    return process;
}

// the replies linked to a terminal, the last of them into said; taken
static int zox_tst_story_said(ecs* world, entity terminal, char* said, size_t size) {
    int count = 0;
    said[0] = 0;
    entity_array_d* replies = zox_linked_collect(world, ArgReplyLink, terminal);
    for (size_t i = 0; i < replies->size; i++) {
        if (zox_has(replies->data[i], ArgResult)) {
            snprintf(said, size, "%s", zox_get(replies->data[i], ArgResult)->value);
            zox_delete(replies->data[i]);
            count++;
        }
    }
    dispose_entity_array_d(replies);
    return count;
}

static void zox_tst_story_speech_check(ecs* world) {
    char said[128];
    const entity terminal = zox_new();
    const entity player = zox_new();
    zox_link(world, terminal, PlayerLink, player);      // the one spoken to
    const entity npc = zox_new();
    set_ZoxName(world, npc, "Mara");
    const entity line = spawn_node_speech(world, "Hello.");
    const entity question = spawn_node_speech(world, "A quest?");
    const entity answers[] = { spawn_node_option(world, "Yes"), spawn_node_option(world, "No") };
    zox_link(world, question, NodeLink, answers[0]);
    zox_link(world, question, NodeLink, answers[1]);

    const entity silent = zox_tst_story_process(world, terminal, npc, question);
    zox_add(silent, Begin);
    zox_tst_check(!zox_tst_story_said(world, terminal, said, sizeof(said)), "linked to no terminal it said [%s]", said);
    zox_tst_check(!terminal_choices(world, terminal) && !zox_getv(silent, NodeEnd), "linked to no terminal it offered or went on");

    const entity plain = zox_tst_story_process(world, terminal, npc, line);
    zox_link(world, plain, ArgReplyLink, terminal);
    zox_add(plain, Begin);
    int count = zox_tst_story_said(world, terminal, said, sizeof(said));
    zox_tst_check(count == 1 && !strcmp(said, "Mara: Hello."), "a line was said %i times as [%s]", count, said);
    zox_tst_check(zox_getv(plain, NodeEnd) && !terminal_choices(world, terminal), "a line with no answers didn't go on");

    const entity asked = zox_tst_story_process(world, terminal, npc, question);
    zox_link(world, asked, ArgReplyLink, terminal);
    zox_add(asked, Begin);
    count = zox_tst_story_said(world, terminal, said, sizeof(said));
    zox_tst_check(count == 1 && !strcmp(said, "Mara: A quest?"), "a question was said %i times as [%s]", count, said);
    zox_tst_check(!zox_getv(asked, NodeEnd), "a question went on before its answer");
    int offered = 0;
    zox_each_child(world, terminal, zox_id(Choice), choice) {
        const int number = zox_getv(choice, IntValue);
        offered++;
        zox_tst_check((number == 1 || number == 2) && !strcmp(zox_getv(choice, ZoxName), number == 1 ? "Yes" : "No"),
            "answer %i is [%s]", number, zox_getv(choice, ZoxName));
    }
    zox_tst_check(offered == 2, "%i answers offered, expected 2", offered);
    char typed[] = "2";
    terminal_line(world, terminal, typed);
    zox_tst_check(zox_get_link(world, asked, NextNodeLink) == answers[1] && zox_getv(asked, NodeEnd), "the answer picked isn't what's next");

    const entity all[] = { silent, plain, asked, line, question, answers[0], answers[1], npc, terminal, player };
    for (size_t i = 0; i < sizeof(all) / sizeof(all[0]); i++) {
        zox_delete(all[i]);
    }
}
