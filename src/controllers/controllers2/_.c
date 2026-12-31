#include "dat/settings.c"
#include "com/_.c"
#include "pre/_.c"
#include "fun/act.c"
#include "sys/_.c"
#include "eve/_.c"
#include "fun/label.c"
#include "fun/view.c"

void import_controllers2(ecs* world) {
    zox_module(controllers2);
    zox_components_controllers2(world);
    zox_systems_controllers2(world);
    zox_events_controllers2(world);
    spawn_prefabs_controllers2(world);
}
// TODO: movement should be done in one system, and we can use a Move float2 in our character - Movement2 and Movement3 - should be a float -1 to 1, and determine intention to move

