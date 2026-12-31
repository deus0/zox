// A 2D world's sky: a viewport-space backdrop for the world render pass, clouds of pictures far behind the ground

#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"

void import_sky2(ecs* world) {
    zox_module(sky2);
    zox_components_sky2(world);
    zox_prefabs_sky2(world);
    shader_skybox2 = spawn_shader_request(world, "shader_skybox2", "skybox2.vert", "skybox2.frag");
    zox_systems_sky2(world);
}
