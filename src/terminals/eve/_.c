// a line told, and where to type again if it's still their turn to pick
static void terminal_stdio_tell(ecs* world, entity terminal, entity request) {
    printf("%s\n%s", zox_get(request, ArgResult)->value,
        !zox_getv(terminal, Busy) && terminal_choices(world, terminal) ? "> " : "");
    fflush(stdout);
    zox_delete(request);
}

// what's told to the real terminal: a command's reply, a line of the game's
static void terminal_stdio_told_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity request = it->entities[i];
        const entity terminal = zox_get_link(world, request, ArgReplyLink);
        if (terminal && zox_has(terminal, TerminalStdio)) {
            terminal_stdio_tell(world, terminal, request);
        }
    }
}

// its choices, a line each, then where to type
static void terminal_stdio_choices_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity terminal = zox_get_parent(world, it->entities[i]);
        if (!zox_has(terminal, TerminalStdio)) {
            continue;
        }
        entity e;
        for (int number = 1; (e = terminal_choice_numbered(world, terminal, number)); number++) {
            printf("  %i. %s\n", number, zox_getv(e, ZoxName));
        }
        printf("> ");
        fflush(stdout);
    }
}

void zox_events_terminals(ecs* world) {
    zox_on_add(terminal_stdio_told_event, [none] args.ArgResultReady);
    zox_on_add(terminal_stdio_choices_event, [none] terminals.ChoicesOffered);
}
