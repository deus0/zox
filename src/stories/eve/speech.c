// a dialogue told in text: a process linked to a terminal (ArgReplyLink, as a command's reply) says its lines there, one after
//  another, and offers a line's choices; with no window it needs no Next

static void story_offer_answers(ecs* world, entity terminal, entity process, entity node) {
    entity last = 0;
    entity option;
    for (int i = 0; (option = zox_get_link_index(world, node, NodeLink, i)) && zox_has(option, DialogueOptionNode); i++) {
        last = terminal_offer(world, terminal, zox_getv(option, ZoxName), i + 1);
        zox_link(world, last, NodeLink, option);
        zox_link(world, last, ValueLink, process);
    }
    if (last) {
        terminal_offered(world, terminal, last);
    } else {
        delayed_node_end(world, process);
    }
}

static void story_say(ecs* world, entity terminal, entity speaker, entity node) {
    char line[640];
    snprintf(line, sizeof(line), "%s: %s", zox_valid(speaker) ? zox_getv(speaker, ZoxName) : "?", zox_getv(node, DialogueText));
    line[0] = toupper((byte) line[0]);      // "elder Mara" begins a line
    terminal_say(world, terminal, line);
}

static void story_speech_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity terminal = zox_get_link(world, e, ArgReplyLink);
        const entity node = zox_get_link(world, e, CurrentNodeLink);
        if (!terminal || !node || !zox_has(node, SpeechNode)) {
            continue;
        }
        story_say(world, terminal, get_speaker_b(world, e), node);
        story_offer_answers(world, terminal, e, node);
    }
}

static void story_answer_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity option = zox_get_link(world, e, NodeLink);
        const entity process = zox_get_link(world, e, ValueLink);
        if (option && process) {
            dialogue_choose(world, process, option);
        }
    }
}
