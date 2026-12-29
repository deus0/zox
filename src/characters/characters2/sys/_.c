#include "bob_spawn_system.c"
#include "flow.c"

static void zox_systems_characters2(ecs* world) {
    zox_system(
        character2_flow_system,
        zoxp_update,
        [in] physics2.Velocity2D,
        [in] transforms.Scale1,
        [in] rendering2.FlipX,
        [in] rendering2.PictureFlip,
        [in] ?physics.Grounded,
        [in] ?physics2.Gravity2D,
        [out] animations.FlowSpeed,
        [out] animations.FlowTurn,
        [out] characters2.Character2Doing
    );
}
