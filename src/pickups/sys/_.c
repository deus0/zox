#include "sounds.c"
#include "touch2.c"

#include "drops.c"

void zox_systems_pickups(ecs* world) {
    zox_filter(
        pickuppers2,
        [in] transforms2.Position2,
        [in] colliders3.SphereRadius,
        [none] pickups.PickUpperer
    );
    // after the bodies moved, as the spheres (colliders3). Each pickup is told by the one worker that has it
    zox_system_ctx(
        pickup2_touch_system,
        zoxp_follow,
        pickuppers2,
        [in] transforms2.Position2,
        [in] colliders3.SphereRadius,
        [in] colliders.CollisionDisabled,
        [none] pickups.Pickup
    );
    zox_system_1(
        character_item_drop_system,
        zoxp_spawn,
        [in] transforms3.Position3D,
        [none] core.DeathDirty,
        [none] characters.Character
    );
    zox_system_1(
        terrain_item_drop_system,
        zoxp_spawn,
        [in] chunks3.VoxelNodeQueue,
        [in] transforms3.Position3D,
        [in] blocks.BlockScale,
        [none] chunks3.Chunk3
    );
    zox_system_1(
        pickup_sound_system,
        zoxp_spawn,
        [in] PickedUp,
        [none] Pickup
    );
}
