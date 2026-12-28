#include "scene.c"
#include "move.c"
#include "texture.c"
#include "model.c"
#include "sound.c"

static void zox_systems_viewers(ecs* world) {
    zox_system(scene_sky_system, zoxp_update, [out] colorz.FogColor, [none] viewers.SceneCamera);
    zox_system(texture_view_fit_system, zoxp_update, [in] layouts.LayoutSize, [none] viewers.TextureView);
    zox_system(model_view_fit_system, zoxp_update, [none] viewers.ModelView);
    zox_system(view_orbit_system, zoxp_update, [in] transforms3.Rotation3D, [in] viewers.ViewOrbit, [out] transforms3.Position3D);
    zox_system(sound_view_wave_system, zoxp_update, [in] core.Target, [in] layouts.LayoutSize, [out] rendering.TextureSize, [out] textures.TextureData, [none] viewers.SoundWave);
    zox_system(sound_view_line_system, zoxp_update, [out] layouts.Anchor, [none] viewers.SoundLine);
    zox_system(sound_view_symbol_system, zoxp_update, [out] interactions.ActiveState, [none] viewers.SoundSymbol);
    zox_system(view_hold_system, zoxp_update, [in] inputs.ZeviceButton, [none] viewers.ActionViewHold);
    zox_system(view_look_system, zoxp_update, [in] inputs.ZevicePointerDelta, [none] viewers.ActionViewLook);
    zox_system(view_fly_system, zoxp_update, [in] inputs.ZeviceStick, [none] viewers.ActionViewFly);
    zox_system(view_lift_system, zoxp_update, [in] inputs.ZeviceStick, [none] viewers.ActionViewLift);
    zox_system(view_dolly_system, zoxp_update, [in] inputs.ZeviceStick, [none] viewers.ActionViewDolly);
    zox_system(view_speed_system, zoxp_update, [in] inputs.ZeviceStick, [none] viewers.ActionViewSpeed);
}
