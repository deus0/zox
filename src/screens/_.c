#include "com/_.c"
#include "fun/_.c"

void import_screens(ecs* world) {
    zox_module(screens);
    zox_components_screens(world);
}
