#include "lid.c"
#include "parts.c"
#include "use.c"
#include "window.c"

void zox_systems_chests(ecs* world) {
    zox_system(
        chest_lid_system,
        zoxp_update,
        [in] chests.ChestOpen,
        [in] chests.ChestRestPosition,
        [in] chests.ChestRestRotation,
        [in] chests.ChestScale,
        [in] rendering.Brightness,
        [in] rendering.BlockBrightness,
        [out] chests.ChestSwing,
    );
    // main thread, it spawns: with the frame's other main thread ones, in the middle of the threaded each is two waits for
    //  every worker (doc/engine/systems.md, tst pipeline_syncs); in spawn its parts are there before the lid and the mask
    zox_system_1(
        chest_parts_system,
        zoxp_spawn,
        [in] chests.ChestOpen,
    );
    zox_system(
        chest_part_mask_system,
        zoxp_update,
        [in] chunks3.CloneVox,
        [in] chests.ChestPart,
        [in] chunks.NodeDepth,
        [out] chests.ChestPartMasked,
        [out] chunks3.VoxelNode,
    );
    // main thread: spawns windows, plays sounds
    zox_system_1(
        chest_use_system,
        zoxp_spawn,
        [in] chests.ChestUseBlock,
        [none] chests.ChestUse,
    );
    // main thread: pops windows out, plays sounds
    zox_system_1(
        chest_window_system,
        zoxp_spawn,
        [in] chests.ChestUseBlock,
        [none] chests.ChestWindow,
    );
}
