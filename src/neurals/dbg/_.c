#include "graph.c"
#include "write.c"
#include "lines.c"
#include "script.c"

void zox_debug_neurals(ecs* world) {
    static const char* launch_args[] = { "--brain" };
    spawn_launch_args(world, zox_lookup(world, "neurals"), launch_args, 1);
    zox_on_add(process_launch_brain, [none] args.ArgInvoke);
    // off until it's asked for: an immediate system is a merge a frame
    zox_system_immediate(brain_script_system, zoxp_writable,
        [out] neurals.BrainScript
    );
    zox_disable(zox_id(brain_script_system));
}
