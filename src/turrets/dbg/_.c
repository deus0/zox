#include "turret_view.c"

static void process_launch_turrets(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "turrets"), argv)) {
            TurretView view = { .stage = 0 };
            snprintf(view.out, sizeof(view.out), "%s", argv[2]);
            const entity e = zox_new();
            zox_set_ptr(e, TurretView, view);
        }
    }
}

void zox_debug_turrets(ecs* world) {
    zoxd(TurretView);
    zox_system_1(
        turret_view_system,
        zoxp_dbg_end,
        [out] turrets.TurretView
    );
    static const char* launch_args[] = { "--turret-view" };
    spawn_launch_args(world, zox_lookup(world, "turrets"), launch_args, 1);
    zox_on_add(process_launch_turrets, [none] args.ArgInvoke);
}
