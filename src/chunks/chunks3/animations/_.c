const double animating_chunk_speed = 0.5;
#include "com/_.c"
#include "pre/_.c"
#include "sys/_.c"

void import_chunks3_animations(ecs* world) {
    zox_module(chunks3_animations);
    zox_components_chunks3_animations(world);
    zox_systems_chunks3_noise(world);
    spawn_prefabs_voxel_animations(world);
}
