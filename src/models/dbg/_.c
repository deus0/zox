#include "edit.c"
#include "features.c"
#include "nodegraph.c"
#include "slices.c"
#include "picture.c"
#include "variety_shape.c"
#include "variety_color.c"
#include "variety.c"

void zox_debug_models(ecs* world) {
    zoxd(ModelSlices);
    zoxd(ModelPicture);
    zoxd(ModelVariety);
    // off till their launch arguments ask for a run, tools never on in a game (tst pipeline_syncs)
    zox_system_1(
        model_slices_system,
        zoxp_dbg_end,
        [out] models.ModelSlices
    );
    zox_disable(zox_id(model_slices_system));
    zox_system_1(
        model_picture_system,
        zoxp_dbg_end,
        [out] models.ModelPicture
    );
    zox_disable(zox_id(model_picture_system));
    zox_system_1(
        model_variety_system,
        zoxp_dbg_end,
        [out] models.ModelVariety
    );
    zox_disable(zox_id(model_variety_system));
}
