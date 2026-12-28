#include "stdio.c"

void zox_systems_terminals(ecs* world) {
    // off till one's spawned (ins/stdio.c): on the main thread, it may end the program
    zox_system_1(
        terminal_stdio_system,
        zoxp_spawn,
        [out] terminals.TerminalLine,
        [in] core.Busy,
        [in] terminals.TerminalWait,
        [none] terminals.TerminalStdio
    );
    zox_disable(zox_id(terminal_stdio_system));
}
