#include "move.c"
#include "game_start.c"
#include "game_end.c"

void zox_systems_controllers2(ecs *world) {
    zox_system(
        controller2_move_system,
        zoxp_update,
        [in] inputs.ZeviceStick,
        [none] inputs.ActionMove
    );
}
