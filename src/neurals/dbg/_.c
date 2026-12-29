#include "read.c"
#include "pendulum.c"
#include "write.c"
#include "graph.c"
#include "lines.c"
#include "open.c"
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
    zox_system_immediate_all(brain_lines_system, zoxp_writable,
        [out] neurals.BrainLines,
        [out] neurals.BrainNumbers
    );
    zox_disable(zox_id(brain_lines_system));
    zox_system(pendulum_system, zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [in] neurals.BrainChances,
        [in] neurals.BrainAction,
        [in] ?neurals.NeuronRate,
        [out] neurals.Pendulum,
        [out] neurals.PendulumAsks,
        [out] neurals.BrainReward
    );
    zox_disable(zox_id(pendulum_system));     // till a brain is given one
}
