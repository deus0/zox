// the real terminal, for a program with no window: lines from stdin, what's told to stdout. manager has its commands (the app)
entity spawn_terminal_stdio(ecs* world, entity manager) {
    const entity e = zox_new();
    zox_set_unique_name(e, "terminal_stdio");
    zox_add(e, TerminalStdio);
    zox_setv(e, TerminalLine, "");
    zox_setv(e, Busy, 0);
    zox_setv(e, TerminalWait, terminal_wait);
    zox_link(world, e, ArgManagerLink, manager);
    zox_add(e, Terminal);
    zox_enable(zox_id(terminal_stdio_system));
    return e;
}
