#ifndef zox_headless
// two phases' systems, off
static void apps_phases_off(ecs* world, entity phase, entity phase2) {
    zox_defer_begin();
    iter it = zox_each_id(world, EcsSystem);
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity in = zox_get_link_internal(world, it.entities[i], EcsDependsOn);
            if (in == phase || in == phase2) {
                zox_disable(it.entities[i]);
            }
        }
    }
    zox_defer_end();
}
#endif

// a program with no window (--headless, or a build with none): what a window's app is to the rest, nothing drawn or heard
entity spawn_headless_app(ecs* world) {
    entity app = zox_new();
    zox_add(app, App);
    zox_add(app, PreInitialize);    // it boots as an app with a window does: its commands, its players
    zox_set_unique_name(app, "headless_app");
    main_app = app;
#ifndef zox_headless
    // no gpu in it: what sends to one or draws with it stays off
    apps_phases_off(world, zoxp_gpu_upload, zoxp_render);
#endif
    zox_enable(zox_id(headless_rest_system));    // in zoxp_render too
    return app;
}

// a minimised window has no screen to wait for either: it rests as one with no window, till it's back
static void app_unseen_event(iter* it) {
    zox_sys_world();
    zox_enable(zox_id(headless_rest_system));
}

static void app_seen_event(iter* it) {
    zox_sys_world();
    if (!headless) {
        zox_disable(zox_id(headless_rest_system));
    }
}

// --headless in a build that has a window: known before any module's imported, so none asks for a screen, a gpu or a sound device
void apps_headless_argument(int argc, char* argv[]) {
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--headless") || !strcmp(argv[i], "-z")) {
            headless = 1;
            nosounds = 1;
            render_backend = zox_render_backend_headless;
        }
    }
}
