// tst: particle_emit_fade, a particle an emitter makes lives and fades (sys/fade.c, on its life): it starts as the emitter
//  made it and its Alpha falls as its life goes
//  - a bare emitter far from anything, the real emit and fade systems, a fixed clock of 0.1s a frame
//  - the first particle seen is followed: its Alpha at first and when it's fallen by a fifth (it starts under whole by its own
//    spread, so the fall is measured on one particle)
static zox_tst_clock zox_tst_particle_emit_fade_clock;
static entity zox_tst_particle_emit_fade_emitter = 0;
static entity zox_tst_particle_emit_fade_particle = 0;
static float zox_tst_particle_emit_fade_first = -1;
static float zox_tst_particle_emit_fade_last = -1;

static byte zox_tst_particle_emit_fade_ready(ecs* world) {
    zox_tst_clock* clock = &zox_tst_particle_emit_fade_clock;
    if (!zox_tst_particle_emit_fade_emitter) {
        if (!zox_tst_particle_prefabs_ready(world) || !zox_tst_clock_prepare(clock, 0.1)) {
            return 0;
        }
        zox_tst_waiting = "the emitter's particle to fade";
        zox_tst_particle_emit_fade_emitter = spawn_particle3D_emitter_at(world, (float3) { 500, 500, 500 }, 2, (float3) { 1, 1, 1 },
            (color) { 200, 200, 200, 255 });
        return 0;
    }
    zox_tst_clock_tick(clock);
    if (!zox_tst_particle_emit_fade_particle) {
        zox_each_begin(Particle3D);
            zox_tst_particle_emit_fade_particle = e;
            zox_tst_particle_emit_fade_first = zox_getv(e, Alpha);
            break;
        zox_each_end();
        return 0;
    }
    if (!zox_valid(zox_tst_particle_emit_fade_particle)) {
        return 1;   // gone without having faded
    }
    zox_tst_particle_emit_fade_last = zox_getv(zox_tst_particle_emit_fade_particle, Alpha);
    return zox_tst_particle_emit_fade_last < zox_tst_particle_emit_fade_first - 0.2f;
}

static void zox_tst_particle_emit_fade_check(ecs* world) {
    zox_tst_clock_check(&zox_tst_particle_emit_fade_clock, "particle_emit_fade");
    zox_log("[tst] [metric] particle_emit_fade: a particle's alpha from [%.2f] to [%.2f]",
        zox_tst_particle_emit_fade_first, zox_tst_particle_emit_fade_last);
    zox_tst_check(zox_tst_particle_emit_fade_first > 0, "the emitter made no particle");
    zox_tst_check(zox_tst_particle_emit_fade_last < zox_tst_particle_emit_fade_first - 0.2f,
        "its particle didn't fade, its alpha from [%.2f] to [%.2f]", zox_tst_particle_emit_fade_first, zox_tst_particle_emit_fade_last);
    zox_setv(zox_tst_particle_emit_fade_emitter, ParticleEmitRate, 0);
}
