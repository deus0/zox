#include "bodies.c"
#include "rest.c"

void zox_systems_muscles(ecs* world) {
    // a near skeleton's bones as bodies on their joints (SimulationNear: fun/bodies.c), after every pose writer
    zox_system(
        bone_bodies_system,
        zoxp_locals,
        [in] rendering3.BoneLinks,
        [out] physics.Mass,
        [out] muscles.MuscleTone,
        [none] bones.Skeleton,
        [none] physics.SimulationNear,
        [none] !muscles.LimbsRest
    );
    zox_system(
        limbs_wake_chunk_system,
        zoxp_update,
        [in] chunks3.ChunkNeighbors,
        [none] chunks3.Chunk3,
        [none] chunks3.ChunkUpdate
    );
    zox_system(
        limbs_wake_system,
        zoxp_update,
        [none] muscles.LimbsRest,
        [none] !bones.Limp
    );
}
