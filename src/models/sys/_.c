#include "colors.c"
#include "fill.c"
#include "sprinkle.c"
#include "stripes.c"
#include "scatter.c"
#include "paint.c"
#include "merge.c"
#include "size.c"
#include "end.c"
#include "block.c"
#include "block_patterns.c"
#include "surface.c"
#include "settings.c"
#include "renderer_lod.c"
#include "crack.c"
#include "load.c"
#include "stack.c"

void zox_systems_models(ecs* world) {
    zox_system(
        vox_file_load_system,
        zoxp_files,
        [in] saves.FolderPath,
        [none] models.VoxFile,
        [none] core.Loading,
    );
    // writes its own octree (locked), reads its model's
    zox_system(
        vox_crack_system,
        zoxp_update,
        [in] textures.VoxCracks,
        [in] models.ModelFrameTarget,
        [in] core.Rate,
        [in] core.Count,
        [in] core.Seed,
        [in] blocks.BlockCrumble,
        [in] chunks3.CloneVox,
        [in] chunks.NodeDepth,
        [out] models.ModelFrame,
        [out] animations.AnimationStart,
        [out] chunks3.VoxelNode,
        [out] colorz.ColorRGBs,
    );
    zox_system(
        renderer_lod_system,
        zoxp_update,
        [in] rendering.RenderDepth,
        [none] models.UpdateRendererLod
    );
    zox_observer(renderer_depth_event, EcsOnSet, [in] rendering.RenderDepth);
    // a model's graph run by its stack (sys/stack.c); prefabs' too (a realm part's models, its bodies' instances)
    //  - the blocks' faces' models first, on the same budget
    zox_system_1(
        model_stack_blocks_system,
        zoxp_spawn,
        [out] models.ModelRun,
        [none] blocks.BlockFacesModel,
        [none] !models.GenerateWfc,
        [none] !models.GenerateWear,
        [none] ?Prefab,
    );
    zox_system_1(
        model_stack_system,
        zoxp_spawn,
        [out] models.ModelRun,
        [none] !blocks.BlockFacesModel,
        [none] !models.GenerateWfc,
        [none] !models.GenerateWear,
        [none] ?Prefab,
    );
    zox_systems_wfc(world);
    zox_systems_wear(world);
    zox_systems_limbs(world);
    zox_systems_flesh(world);
    // its settings: spawned under the settings entity, applied when one changes
    models_settings_events(world);
}
