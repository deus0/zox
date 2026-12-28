#include "scene.c"
#include "move.c"
#include "texture.c"
#include "model.c"

static void zox_systems_viewers(ecs* world) {
    zox_system(scene_sky_system, zoxp_update, [out] colorz.FogColor, [none] viewers.SceneCamera);
    zox_system(texture_view_fit_system, zoxp_update, [in] layouts.LayoutSize, [none] viewers.TextureView);
    zox_system(model_view_fit_system, zoxp_update, [none] viewers.ModelView);
    zox_system(view_orbit_system, zoxp_update, [in] transforms3.Rotation3D, [in] viewers.ViewOrbit, [out] transforms3.Position3D);
    zox_system(view_hold_system, zoxp_update, [in] inputs.ZeviceButton, [none] viewers.ActionViewHold);
    zox_system(view_look_system, zoxp_update, [in] inputs.ZevicePointerDelta, [none] viewers.ActionViewLook);
    zox_system(view_fly_system, zoxp_update, [in] inputs.ZeviceStick, [none] viewers.ActionViewFly);
    zox_system(view_lift_system, zoxp_update, [in] inputs.ZeviceStick, [none] viewers.ActionViewLift);
    zox_system(view_dolly_system, zoxp_update, [in] inputs.ZeviceStick, [none] viewers.ActionViewDolly);
    zox_system(view_speed_system, zoxp_update, [in] inputs.ZeviceStick, [none] viewers.ActionViewSpeed);
}
