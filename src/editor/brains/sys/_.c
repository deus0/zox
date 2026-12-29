#include "live.c"

// what's live in an open window, each its own rows. With none open they match nothing
static void zox_systems_brains(ecs* world) {
    zox_system(
        brain_glow_system,
        zoxp_update,
        [in] core.Target,
        [out] rendering.FillColor,
        [out] rendering.OutlineColor,
        [none] brains.BrainGlow
    );
    zox_system(
        brain_picture_system,
        zoxp_update,
        [in] core.Target,
        [out] textures.TextureData,
        [none] brains.BrainPicture
    );
    zox_system(
        brain_footing_system,
        zoxp_update,
        [in] core.Target,
        [in] rendering.TextureSize,
        [out] textures.TextureData,
        [none] brains.BrainFooting
    );
    zox_system(
        brain_wire_system,
        zoxp_update,
        [in] brains.BrainWire,
        [out] colorz.Color,
        [out] lines.LineThickness
    );
    zox_system(
        brain_field_system,
        zoxp_update,
        [in] core.Target,
        [in] brains.BrainField,
        [out] texts.TextData
    );
    zox_system(
        brain_window_system,
        zoxp_update,
        [in] core.Target,
        [in] brains.BrainDrawn,
        [out] brains.BrainRewardSeen
    );
}
