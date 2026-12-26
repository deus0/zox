#include "slices.c"

void zox_debug_models(ecs* world) {
    zoxd(ModelSlices);
    zox_system_1(
        model_slices_system,
        zoxp_dbg_end,
        [out] models.ModelSlices
    );
}
