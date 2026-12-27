#include "lines.c"

static byte zox_tst_terminals_ready(ecs* world) {
    return 1;
}

void zox_tsts_terminals(ecs* world) {
    (void) world;
    zox_tst_add("terminal_lines", zox_tst_terminals_ready, zox_tst_terminal_lines_check, 10);
    zox_tst_set_setup("terminal_lines", zox_tst_terminal_lines_setup, 1);
}
