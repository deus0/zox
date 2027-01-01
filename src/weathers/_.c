// Weather conditions and their ECS tags, and the wind over everything.
#include "set/_.c"
#include "com/_.c"

void import_weathers(ecs* world) {
    zox_module(weathers);
    zox_components_weathers(world);
}
