
byte is_log_shaders = 0;
#define directory_shaders "shaders"
int files_count_shaders = 0;
// NOTE: For some reason it  breaks on lower precision than high
byte shader_precision = 2;
entity *files_shaders;
string_hashmap *files_hashmap_shaders;
zox_tag(ShaderFile);
zoxc_int(ShaderUboLimit);
zoxc_fixed_string(ShaderVertexFile, 64);
zoxc_fixed_string(ShaderFragmentFile, 64);
zoxc_arrayd(ShaderSource, char);
#include "set/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "ins/files.c"
#include "fun/io.c"
#include "sys/load.c"
#include "sys/requests.c"
#include "sys/_.c"
#include "eve/_.c"

void dispose_shaders(ecs *world, void *ctx) {
    dispose_files_shaders();
}

void import_shaders(ecs* world) {
    zox_module(shaders);
    zoxd_tag(ShaderFile);
    zoxd_int(ShaderUboLimit);
    zoxd_fixed_string(ShaderVertexFile);
    zoxd_fixed_string(ShaderFragmentFile);
    zoxd_arrayd(ShaderSource);
    // zoxd_tag(Shader)
    zox_module_dispose(dispose_shaders);
    spawn_prefabs_shaders(world);
    spawn_file_types_shaders(world);
    zox_systems_shaders(world);
    zox_events_shaders(world);
}
