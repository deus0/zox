#include "target.c"
#include "chase.c"
#include "crowd.c"

// an npc2 writes to its body, another entity: in zoxp_update. The body goes by it in zoxp_contacts, there's a barrier between
//  (characters2/sys/move.c)
static void zox_systems_npcs2(ecs* world) {
    zox_system(
        npc2_target_system,
        zoxp_update,
        [out] core.Target,
        [none] npcs2.Npc2Hunts
    );
    zox_system(
        npc2_chase_system,
        zoxp_update,
        [in] core.Target,
        [in] ai.MoveToBuffer,
        [in] timing.ClockTime,
        [none] npcs2.Npc2
    );
    zox_filter(
        crowd2,
        [in] transforms2.Position2,
        [in] transforms.Scale1,
        [none] characters2.Character2D
    );
    zox_system_ctx(
        character2_crowd_system,
        zoxp_contacts,
        crowd2,
        [in] transforms2.Position2,
        [in] transforms.Scale1,
        [in] characters.CharacterSpeed,
        [out] physics2.Acceleration2D,
        [none] characters2.Character2D,
        [none] !controllers2.PlayerCharacter2
    );
}
