int spawn_characters2D_count = 64;
int2 character2DTextureSize = { 16, 16 };
#define character2_pixels 32     // of a picture by a graph, across its size (Scale1): two tiles of 16

#include "com/_.c"
#include "set/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/spawn_many.c"
#include "fun/turn.c"
#include "fun/slow.c"
#include "sys/_.c"
#include "eve/_.c"

void import_characters2(ecs* world) {
    zox_module(characters2);
    zox_components_characters2(world);
    spawn_prefabs_characters2(world);
    zox_events_characters2(world);
    zox_systems_characters2(world);
}
