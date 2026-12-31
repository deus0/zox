
#include "com/_.c"
#include "lines2/_.c"
#include "lines3/_.c"

void import_lines(ecs* world) {
    zox_module(lines);
    zox_components_lines(world);
    zox_add_module(lines2);
    zox_add_module(lines3);
}
