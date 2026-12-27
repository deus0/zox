// tst: terminal_lines, what's typed on a terminal is answered: a command's reply and a wrong one's, a choice by its number and by
//  a word of it in any case, a word two of them have and one none has told to pick again; one picked, the rest are gone

static char zox_tst_terminal_picked[64];

static void zox_tst_terminal_picked_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        snprintf(zox_tst_terminal_picked, sizeof(zox_tst_terminal_picked), "%s", zox_getv(it->entities[i], ZoxName));
    }
}

// the last thing said to it, taken
static const char* zox_tst_terminal_said(ecs* world, entity terminal) {
    static char said[256];
    said[0] = 0;
    zox_each_linked(world, ArgReplyLink, terminal, reply) {
        snprintf(said, sizeof(said), "%s", zox_get(reply, ArgResult)->value);
        zox_delete(reply);
    }
    return said;
}

static void zox_tst_terminal_type(ecs* world, entity terminal, const char* typed, const char* picked, const char* said) {
    entity choices[2];
    const char* words[] = { "go to the mill", "go to the shore" };
    for (int i = 0; i < 2; i++) {
        choices[i] = terminal_offer(world, terminal, words[i], i + 1);
    }
    terminal_offered(world, terminal, choices[1]);
    char line[64];
    snprintf(line, sizeof(line), "%s", typed);
    terminal_line(world, terminal, line);
    const char* got = zox_tst_terminal_said(world, terminal);
    zox_tst_check(!strcmp(got, said), "[%s] was answered [%s], expected [%s]", typed, got, said);
    zox_tst_check(!strcmp(zox_tst_terminal_picked, picked), "[%s] picked [%s], expected [%s]", typed, zox_tst_terminal_picked, picked);
    zox_tst_check(terminal_choices(world, terminal) == (*picked ? 0 : 2), "[%s] left %i choices", typed, terminal_choices(world, terminal));
    zox_tst_terminal_picked[0] = 0;
    for (int i = 0; i < 2; i++) {
        if (zox_valid(choices[i])) {
            zox_delete(choices[i]);
        }
    }
}

static void zox_tst_terminal_lines_setup(void) {
    ecs* world = zox_tst_world;
    zox_on_add(zox_tst_terminal_picked_event, [none] terminals.ChoicePicked);
}

static void zox_tst_terminal_lines_check(ecs* world) {
    const char* again = "Pick one by its number or a word of it.";
    const entity terminal = zox_new();
    const entity manager = zox_new();
    zox_link(world, terminal, ArgManagerLink, manager);
    spawn_arg(world, manager, "dance");
    zox_tst_terminal_type(world, terminal, "2", "go to the shore", "");
    zox_tst_terminal_type(world, terminal, "  Mill\r", "go to the mill", "");
    zox_tst_terminal_type(world, terminal, "GO TO THE SHORE", "go to the shore", "");
    zox_tst_terminal_type(world, terminal, "go", "", again);
    zox_tst_terminal_type(world, terminal, "mil", "", again);
    zox_tst_terminal_type(world, terminal, "3", "", again);
    zox_tst_terminal_type(world, terminal, "/danse", "", "Unknown command. Type /help");
    zox_delete(terminal);
    zox_delete(manager);
}
