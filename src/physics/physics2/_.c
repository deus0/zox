#include "com/_.c"
#include "fun/_.c"
#include "sys/_.c"

void import_physics2(ecs* world) {
    zox_module(physics2);
    zox_components_physics2(world);
    zox_systems_physics2(world);
}
