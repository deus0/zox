#include "castbar.c"

void zox_systems_actions_ui(ecs* world) {
    zox_system(
        castbar_system,
        zoxp_update,
        [out] CastAction,
        [out] ui.BarLevel,
        [none] Castbar
    );
}
