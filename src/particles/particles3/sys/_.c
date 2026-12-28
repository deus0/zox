#include "emit.c"
#include "stream.c"
#include "render.c"
#include "fade.c"

void zox_systems_particles3(ecs* world) {
    zox_observer(particle3_fade_on_life, EcsOnSet,
        [in] timing.DestroyInTime,
        [out] animations.FadeOutTime,
        [out] animations.AnimationStart,
        [none] Particle3D);
    // batches (zox_bulk_spawn) at the frame's end: an immediate system there adds no merge, in zoxp_spawn it splits the main thread's run
    zox_system_immediate_all(
        particle3_stream_system,
        zoxp_writable,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [in] colorz.Color,
        [in] particles.ParticleEmitRate,
        [in] particles.ParticleLife,
        [in] physics3.Gravity3D,
        [in] rendering.Brightness,
        [in] transforms.LocalScale1,
        [none] particles3.ParticleStreamer
    );
    zox_system_immediate_all(
        particle3d_emit_system,
        zoxp_writable,
        [in] transforms3.Position3D,
        [in] particles.ParticleEmitRate,
        [in] transforms3.Bounds3D,
        [in] colorz.Color,
        [in] rendering.Brightness,
        [none] Particle3DEmitter,
        [none] !particles3.ParticleStreamer
    );
    zox_render3_system(2,
        particle3d_render_system,
        [in] transforms3.Position3D,
        [in] colorz.Color,
        [in] rendering.Alpha,
        [in] transforms.Scale1,
        [in] rendering.Brightness,
        [in] ?transforms3.Rotation3D,
        [in] ?rendering.BlockBrightness,
        [none] Particle3D
    );
}
