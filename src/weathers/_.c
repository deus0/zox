// Weather conditions and their ECS tags, and the wind over everything.
#include "set/_.c"
zox_tag(Weather);

void import_weathers(ecs* world) {
    zox_module(weathers);
    zoxd_tag(Weather);
}
