// /hour 18.5: every realm's time of day, 0 midnight to 24 (realm_hour_set)
//  - the terminal's and the control pipe's (debug/ins/control.c)
#define hour_usage "Usage: /hour <0 to 24>"

entity spawn_hour_arg(ecs* world, entity manager) {
    const entity arg = spawn_arg(world, manager, "hour");
    set_ArgUsage(world, arg, hour_usage);
    return arg;
}

static const char* hour_run(ecs* world, const char* text) {
    double hour;
    if (!parse_arg_number(text, &hour) || hour < 0 || hour > 24) {
        return hour_usage;
    }
    byte any = 0;
    zox_each_begin(Sun);
        any |= realm_hour_set(world, zox_get_parent(world, e), hour);
    zox_each_end();
    return any ? "The hour is set" : "No sun here";
}

static void hour_app_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        spawn_hour_arg(world, it->entities[i]);
    }
}

static void hour_invoked(ecs* world, entity request) {
    const entity arg = zox_get_link(world, request, ArgLink);
    if (zox_valid(arg) && !strcmp(zox_getv(arg, ZoxName), "hour")) {
        finish_arg(world, request, hour_run(world, zox_get(request, ArgText)->value));
    }
}

static void hour_arg_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        hour_invoked(world, it->entities[i]);
    }
}
