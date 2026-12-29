#include "settings.c"
#include "rest.c"

void zox_systems_apps(ecs* world) {
    // off till the program has no window, or it's minimised (fun/headless.c)
    // main thread: it sleeps what is left of the frame. Before the clock is read (zoxp_end): after it nothing of the frame counted,
    //  and a whole sixtieth was slept on top of it
    zox_system_1(
        headless_rest_system,
        zoxp_render,
        [none] apps.App
    );
    zox_disable(zox_id(headless_rest_system));
    // NOTE: Needs mainthread for GPU settings
    /*zox_system_1(
        app_boot_system,
        zoxp_spawn,
        [none] apps.App,
        [none] core.Initialize,
    );*/
}
