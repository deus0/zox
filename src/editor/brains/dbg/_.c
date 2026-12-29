#include "watch.c"

static void zox_debug_brains(ecs* world) {
    zoxd(BrainWatch);
    // off till its launch argument asks for it
    zox_system_1(
        brain_watch_system,
        zoxp_dbg_end,
        [out] brains.BrainWatch
    );
    zox_disable(zox_id(brain_watch_system));
    static const char* launch_args[] = { "--view-brain", "--view-brain-out" };
    spawn_launch_args(world, zox_lookup(world, "brains"), launch_args, 2);
    zox_on_add(process_launch_view_brain, [none] args.ArgInvoke);
    const entity e = zox_new();
    zox_set_name(e, "brain_watch");
    zox_set(e, BrainWatch, { { 0 } });
}
