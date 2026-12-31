
#include "set/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "mat/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"

void zox_shaders_rendering2(ecs *world) {
    spawn_material_textured2(world);
    spawn_material_matrixui(world);
    spawn_materials_render_textures(world);
}

void import_rendering2(ecs* world) {
    zox_module(rendering2);
    zox_module_dispose(dispose_ui_layers);
    zox_components_basics2(world);
    zox_systems_basics2D(world);
    zox_events_rendering2(world);
    zox_shaders_rendering2(world);
}
