#include "view_floor.c"
#include "smash_view.c"
#include "block_shot.c"

static void process_launch_vodes(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], zox_lookup(world, "vodes"), argv)) {
            continue;
        }
        if (!strcmp(argv[1], "--smash-view") || !strcmp(argv[1], "--hit-view")) {
            SmashView view = { .solid = argv[1][2] == 'h' };
            snprintf(view.out, sizeof(view.out), "%s", argv[2]);
            const entity e = zox_new();
            zox_set_ptr(e, SmashView, view);
            zox_enable(zox_id(smash_view_system));
        } else if (!strcmp(argv[1], "--block-shot")) {
            BlockShot shot = { .time = 0 };
            // <folder>:<names>[:use]
            sscanf(argv[2], "%199[^:]:%199[^:]:%7s", shot.out, shot.names, shot.use);
            const entity e = zox_new();
            zox_set_ptr(e, BlockShot, shot);
            zox_enable(zox_id(block_shot_system));
        }
    }
}

void zox_debug_vodes(ecs* world) {
    zoxd(SmashView);
    zoxd(BlockShot);
    // off till its launch argument asks for a run, a tool never on in a game (tst pipeline_syncs)
    zox_system_1(
        smash_view_system,
        zoxp_dbg_end,
        [out] vodes.SmashView
    );
    zox_disable(zox_id(smash_view_system));
    zox_system_1(
        block_shot_system,
        zoxp_dbg_end,
        [out] vodes.BlockShot
    );
    zox_disable(zox_id(block_shot_system));
    static const char* launch_args[] = { "--smash-view", "--hit-view", "--block-shot" };
    spawn_launch_args(world, zox_lookup(world, "vodes"), launch_args, 3);
    zox_on_add(process_launch_vodes, [none] args.ArgInvoke);
}
