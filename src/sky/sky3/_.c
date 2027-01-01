// Cube sky rendering uses the per-camera RenderView for atmosphere and lighting.
#include "com/_.c"
entity shader_skybox;
static entity prefab_skybox;
entity shader_cloud;
entity prefab_cloud;

#include "pre/shader.c"
#include "pre/cloud.c"
#include "pre/skybox.c"
#include "ins/skybox.c"
#include "sys/spawn.c"
#include "sys/drift.c"
#include "sys/_.c"

void import_sky3(ecs* world) {
    zox_module(sky3);
    zox_components_sky3(world);
    prefab_cloud = spawn_prefab_cloud(world);
    shader_cloud = spawn_shader_cloud(world);
    zox_systems_sky3(world);
    prefab_skybox = spawn_prefab_skybox(world);
    shader_skybox = spawn_shader_request(world, "shader_skybox", "skybox.vert", "skybox.frag");
}
