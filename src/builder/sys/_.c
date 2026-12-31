#include "build.c"
#include "texture.c"
#ifdef zox_debug
#include "watch.c"
#endif

void zox_systems_builder(ecs* world) {
    // main thread: it spawns
    zox_system_1(
        builder_build_system,
        zoxp_spawn,
        [in] core.ZoxName,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [none] builder.Build,
        [none] !builder.BuilderDone
    );
    // the texture it reads is drawn in zoxp_begin, before a merge
    zox_system(
        builder_texture_system,
        zoxp_update,
        [in] rendering.FillColor,
        [out] textures.TextureData,
        [out] rendering.TextureSize,
        [none] builder.BuilderTextureWaits
    );
#ifdef zox_debug
    // main thread: it reads and spawns
    zox_system_1(
        builder_watch_system,
        zoxp_spawn,
        0
    );
#endif
}
