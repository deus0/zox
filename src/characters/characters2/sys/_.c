#include "bob_spawn_system.c"
#include "flow.c"
#include "move.c"
#include "slow.c"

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
    zox_system(
        character2_slow_system,
        zoxp_update,
        [out] characters2.Slowed
    );
    // after a barrier: whoever drives it asked it to go in zoxp_update, by another worker (a player's has no CharacterSpeed, its
    //  controller pushes it)
    zox_system(
        character2_move_system,
        zoxp_contacts,
        [out] characters2.Movement2,
        [in] characters.CharacterSpeed,
        [out] physics2.Acceleration2D,
        [out] rendering2.FlipX,
        [none] characters2.Character2D
    );
}
