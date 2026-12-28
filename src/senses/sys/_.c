#include "notice.c"
#include "sensed.c"

void zox_systems_senses(ecs* world) {
    // whoever can be sensed
    zox_filter(sense_sources,
        [in] transforms3.Position3D,
        [in] ?physics3.Velocity3D,
        [in] ?rendering.Brightness,
        [in] ?rendering.BlockBrightness,
        [none] characters.Character,
        [none] !core.Dead
    );
    zox_system_ctx_1(
        sense_notice_system,
        zoxp_spawn,
        sense_sources,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] transforms3.Bounds3D,
        [in] senses.SightDistance,
        [in] senses.SightCone,
        [in] senses.HearingDistance,
        [in] cameras.SkyTint
    );
    zox_system(
        sensed_system,
        zoxp_update,
        [out] transforms3.Position3D,
        [out] senses.Clarity,
        [out] senses.SeenAt,
        [out] senses.HeardAt,
        [none] senses.Sensed
    );
}
