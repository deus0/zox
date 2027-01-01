#include "com/_.c"
#include "pre/camera2.c"
#include "sys/_.c"

void spawn_prefabs_cameras2(ecs* world) {
    spawn_prefab_camera2D_follower(world, prefab_camera);
}

void import_cameras2(ecs* world) {
    zox_module(cameras2);
    zox_components_cameras2(world);
    zoxd_systems_cameras2(world);
    spawn_prefabs_cameras2(world);
}
