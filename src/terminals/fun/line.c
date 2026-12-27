// where a line typed is answered, on whichever terminal: a command (/name), or one of the choices open by its number or
//  its words. What's told goes the way a command's reply does (args.ArgResultReady), so a front has one thing to show

// text for a terminal to show
void terminal_say(ecs* world, entity terminal, const char* text) {
    const entity e = zox_new();
    zox_link(world, e, ArgReplyLink, terminal);
    finish_arg(world, e, text);
}

// a command line's arg (/name argument, /set <setting> <value>), its argument trimmed; 0 and why if none (the terminals'
//  and the control pipe's, debug/ins/control.c)
entity terminal_command(ecs* world, entity manager, char* line, char** argument_out, const char** error) {
    char* name = line + 1;
    char* argument = name + strcspn(name, " \t");
    if (*argument) {
        *argument++ = 0;
        argument += strspn(argument, " \t");
    }
    const byte setting = !strcmp(name, "set");
    if (setting) {
        name = argument;
        argument = name + strcspn(name, " \t");
        if (*argument) {
            *argument++ = 0;
            argument += strspn(argument, " \t");
        }
        if (!*name || !*argument) {
            *error = "Usage: /set <setting> <value>";
            return 0;
        }
    }
    argument[strcspn(argument, "\r\n")] = 0;
    size_t length = strlen(argument);
    while (length && (argument[length - 1] == ' ' || argument[length - 1] == '\t')) {
        argument[--length] = 0;
    }
    const entity arg = find_arg(world, manager, name);
    if (!arg || setting != zox_has(arg, SetSetting)) {
        *error = setting ? "Unknown setting. Type /help" : "Unknown command. Type /help";
        return 0;
    }
    *argument_out = argument;
    return arg;
}

// a terminal's choice open by its number, 0 if there's none
static entity terminal_choice_numbered(ecs* world, entity terminal, int number) {
    iter it = zox_children(world, terminal);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, Choice) && zox_getv(e, IntValue) == number) {
                zox_children_end(it);
                return e;
            }
        }
    }
    return 0;
}

// how many it has open
int terminal_choices(ecs* world, entity terminal) {
    int count = 0;
    while (terminal_choice_numbered(world, terminal, count + 1)) {
        count++;
    }
    return count;
}

// one of the choices a terminal's player gets, its number from 1. The game puts on it what it means: picked, it has ChoicePicked,
//  zox_on_add(fn, [none] terminals.ChoicePicked). After the last of them, terminal_offered
entity terminal_offer(ecs* world, entity terminal, const char* words, int number) {
    const entity e = zox_new();
    zox_set_parent(world, e, terminal);
    zox_add(e, Choice);
    set_ZoxName(world, e, words);
    zox_setv(e, IntValue, number);
    return e;
}

void terminal_offered(ecs* world, entity terminal, entity last) {
    zox_add(last, ChoicesOffered);
    zox_setv(terminal, Busy, 0);
}

// takes one, the rest go. Busy till the game offers more: a line typed ahead waits for them
void terminal_pick(ecs* world, entity terminal, entity choice) {
    entity_array_d* open = zox_children_collect(world, terminal, zox_id(Choice));
    zox_setv(terminal, Busy, 1);
    for (size_t i = 0; i < open->size; i++) {
        zox_remove(open->data[i], Choice);
    }
    zox_add(choice, ChoicePicked);
    for (size_t i = 0; i < open->size; i++) {
        zox_delete(open->data[i]);
    }
    dispose_entity_array_d(open);
}

// the first length letters the same, in any case
static byte terminal_same(const char* a, const char* b, size_t length) {
    for (size_t i = 0; i < length; i++) {
        if (tolower((byte) a[i]) != tolower((byte) b[i])) {
            return 0;
        }
    }
    return 1;
}

// is said in words as a run of whole words, any case: "north" in "go north"
static byte terminal_words_in(const char* words, const char* said) {
    const size_t length = strlen(said);
    for (const char* c = words; *c; c++) {
        if ((c == words || c[-1] == ' ') && terminal_same(c, said, length) && !isalnum((byte) c[length])) {
            return 1;
        }
    }
    return 0;
}

// the choice a line means: its number, its words, or those only it has; 0 if none, or more than one
static entity terminal_choice_said(ecs* world, entity terminal, const char* line) {
    char* end;
    const long number = strtol(line, &end, 10);
    if (end != line && !*end) {
        return terminal_choice_numbered(world, terminal, number);
    }
    entity found = 0;
    int matches = 0;
    for (int i = 1;; i++) {
        const entity e = terminal_choice_numbered(world, terminal, i);
        if (!e) {
            return matches == 1 ? found : 0;
        }
        const char* words = zox_getv(e, ZoxName);
        if (strlen(words) == strlen(line) && terminal_same(words, line, strlen(line))) {
            return e;
        }
        if (terminal_words_in(words, line)) {
            found = e;
            matches++;
        }
    }
}

// answers a line typed (it's cut up): a command's reply comes to the terminal, a choice is picked
void terminal_line(ecs* world, entity terminal, char* line) {
    line += strspn(line, " \t");
    for (size_t length = strlen(line); length && isspace((byte) line[length - 1]);) {
        line[--length] = 0;
    }
    if (!*line) {
        return;
    }
    if (*line == '/') {
        char* argument;
        const char* error = "Commands are unavailable";
        const entity manager = zox_get_link(world, terminal, ArgManagerLink);
        const entity arg = manager ? terminal_command(world, manager, line, &argument, &error) : 0;
        if (arg) {
            invoke_arg(world, arg, terminal, argument);
        } else {
            terminal_say(world, terminal, error);
        }
        return;
    }
    const entity choice = terminal_choice_said(world, terminal, line);
    if (choice) {
        terminal_pick(world, terminal, choice);
    } else {
        terminal_say(world, terminal, terminal_choices(world, terminal) ? "Pick one by its number or a word of it." : line);
    }
}
