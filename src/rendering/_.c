/*
 * +------------------------------------------------------------------+
 * | Zox Module: Rendering                                            |
 * |                                                                  |
 * |  Meshes - Materials - Shaders - GPU - Cameras                    |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
#include "mcr/render_systems.c"
#define max_layers2D 256
byte zox_new_ui_renderer = 1;
#include "com/_.c"
#include "set/_.c"
#include "dat/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "sys/_.c"
#include "shd/_.c"
#include "fun/gpu_links.c"
#include "fun/initialize.c"
#include "eve/_.c"
#ifdef zox_tests
    #include "tst/fixture.c"   // before rendering2 and rendering3's tests
#endif
#include "dbg/_.c"
#include "rendering2/_.c"
#include "rendering3/_.c"
#include "cameras/_.c"

#ifdef zox_tests
    #include "tst/_.c"
#endif

void import_rendering(ecs* world) {
    zox_module(rendering);
    zox_launch_help("Game",
        "        --fog <n>           the Fog setting, 0 to 1 (i.e. 0.03 to see far)\n"
        "        --fades, --nofades  the Fades setting: chunks dithered in and out, or shown at once\n"
        "        --studio-light      the Studio Light setting: models and people lit as the picture tool lights them, --studio-shadows their own shadows too\n");
    zox_gpu_share_block("RenderView", zox_render_view_binding);
    zox_gpu_share_block("RenderEyes", zox_render_eyes_binding);
    initialize_render_loop();
    // ecs defines
    zox_components_rendering(world);
    zox_systems_rendering(world);
    zox_events_rendering(world);
    spawn_prefabs_rendering(world);
    static const char* launch_args[] = { "-e", "--opengles", "--nopost", "--fog", "--fades", "--nofades", "--studio-light", "--studio-shadows" };
    spawn_launch_args(world, zox_lookup(world, "rendering"), launch_args, 8);
    zox_module_dispose(on_module_dispose_rendering);
    // prefab spawning
    zox_add_module(shaders);
    zox_add_module(rendering2);
    zox_add_module(rendering3);
    zox_add_module(render_cameras);
    if (headless) {     // no gpu to clear with: its calls aren't loaded
        zox_disable(zox_id(viewport_clear_system));
    }
#ifdef zox_tests
    zox_tsts_rendering(world);
#endif
}

