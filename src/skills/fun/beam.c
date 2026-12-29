// a beam seen from a to b for a moment, and sparks where it ends: particles in a line, for what hits at once (sys/laser.c)
//  - a bright core as thin as its colour is wide round it, both past 1 so they bloom
#define beam_step 0.03f         // metres from one to the next
#define beam_time 0.22f         // seconds it's seen, fading
#define beam_wide 6.0f          // its colour's size, voxels
#define beam_thin 2.5f          // its core's
#define beam_glow 1.4f
#define beam_pale 0.75f         // its core's way from its colour to white
#define beam_spark_count 10
#define beam_spark_life 0.35f
#define beam_spark_speed 1.6f   // each way
#define beam_spark_back 1.2f    // back along the beam

static void spawn_beam_bit(ecs* world, float3 position, color fill, float size) {
    const entity e = spawn_particle3(world, position, float3_zero, fill);
    zox_setv(e, Gravity3D, float3_zero);
    zox_setv(e, Scale1, size);
    zox_setv(e, Brightness, beam_glow);
    zox_setv(e, DestroyInTime, beam_time);
}

void spawn_beam(ecs* world, float3 a, float3 b, color fill, byte is_hit) {
    const float3 along = float3_sub(b, a);
    const int count = 1 + (int) (float3_length(along) / beam_step);
    const color core = color_mix(color_white, fill, beam_pale);
    for (int i = 0; i <= count; i++) {
        const float3 at = float3_add(a, float3_scale(along, i / (float) count));
        spawn_beam_bit(world, at, i % 2 ? core : fill, i % 2 ? beam_thin : beam_wide);
    }
    if (!is_hit) {
        return;
    }
    const particle3_burst sparks = {
        .position = b,
        .velocity = float3_scale(float3_normalize(along), -beam_spark_back),
        .spread = float3_single(beam_spark_speed),
        .gravity = { 0, -4, 0 },
        .life = beam_spark_life,
        .fallback = fill,
        .count = beam_spark_count };
    spawn_particle3_burst(world, 0, &sparks, (uint) (zox_current_time * 1000));
}
