#include "looks.c"
#include "trees.c"

static void process_launch_zeland(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], zox_lookup(world, "zoxgame"), argv)) {
            continue;
        }
        const entity e = zox_new();
        if (!strcmp(argv[1], "--zeland-trees")) {
            ZelandTrees trees = { .shot = 0 };
            snprintf(trees.out, sizeof(trees.out), "%s", argv[2]);
            zox_set_ptr(e, ZelandTrees, trees);
        } else {
            ZelandLooks looks = { .look = -1 };
            snprintf(looks.out, sizeof(looks.out), "%s", argv[2]);
            zox_set_ptr(e, ZelandLooks, looks);
        }
    }
}

void zox_debug_zeland(ecs* world) {
    zoxd(ZelandLooks);
    zoxd(ZelandTrees);
    zoxd_tag(ZelandTreeShown);
    zox_system_1(
        zeland_looks_system,
        zoxp_dbg_end,
        [out] zoxgame.ZelandLooks
    );
    zox_system_1(
        zeland_trees_system,
        zoxp_dbg_end,
        [out] zoxgame.ZelandTrees
    );
    static const char* launch_args[] = { "--zeland-looks", "--zeland-trees" };
    spawn_launch_args(world, zox_lookup(world, "zoxgame"), launch_args, 2);
    zox_on_add(process_launch_zeland, [none] args.ArgInvoke);
}
