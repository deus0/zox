#define directory_textures "textures"
string_hashmap *files_hashmap_textures;

#include "com/_.c"
#include "fun/_.c"
#include "pre/texture.c"
#include "ins/files.c"
#include "sys/save.c"
#include "fun/assets.c"
#include "sys/load.c"
#include "lines.c"
#include "sys/_.c"
#include "eve/_.c"

void import_textures_io(ecs* world) {
    zox_module(textures_io);
    zox_module_dispose(dispose_textures_files);
    zox_components_textures_io(world);
    spawn_file_types_textures(world);
    zox_systems_textures_io(world);
    zox_events_textures_io(world);
}
