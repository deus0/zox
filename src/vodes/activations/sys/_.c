#include "activate.c"
#include "heard.c"

void zox_systems_activations(ecs* world) {
    zox_system(
        block_activate_system,
        zoxp_update,
        [in] core.TriggerActionB,
        [none] !raycasts.RaycastHanded
    );
    zox_system(
        heard_switches_system,
        zoxp_update,
        [out] chunks3edits.HeardSwitches,
        [none] chunks3edits.SwitchesHeard
    );
}
