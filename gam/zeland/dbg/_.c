#include "looks.c"

static void process_launch_zeland(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "zoxgame"), argv)) {
            ZelandLooks looks = { .look = -1 };
            snprintf(looks.out, sizeof(looks.out), "%s", argv[2]);
            const entity e = zox_new();
            zox_set_ptr(e, ZelandLooks, looks);
        }
    }
}

void zox_debug_zeland(ecs* world) {
    zoxd(ZelandLooks);
    zox_system_1(
        zeland_looks_system,
        zoxp_dbg_end,
        [out] zoxgame.ZelandLooks
    );
    static const char* launch_args[] = { "--zeland-looks" };
    spawn_launch_args(world, zox_lookup(world, "zoxgame"), launch_args, 1);
    zox_on_add(process_launch_zeland, [none] args.ArgInvoke);
}
