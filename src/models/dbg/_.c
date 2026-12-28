#include "slices.c"

void zox_debug_models(ecs* world) {
    zoxd(ModelSlices);
    // off till its launch argument asks for a run, a tool never on in a game (tst pipeline_syncs)
    zox_system_1(
        model_slices_system,
        zoxp_dbg_end,
        [out] models.ModelSlices
    );
    zox_disable(zox_id(model_slices_system));
}
