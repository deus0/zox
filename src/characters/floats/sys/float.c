// one that floats (FloatHeight): held up against its weight, pushed up as its bell closes, sinking as it opens
//  - its pushes are one with its beats' mean, so over a beat they only lift and lower it, and a weak spring keeps it
//    round its height over the ground: a force each, so what shoves it moves it and it comes back
//  - it feels its ground by a probe (SurfaceProbe, answered by its terrain by the next frame); over none it sinks
void float_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Velocity3D);
    zox_sys_in(Gravity3D);
    zox_sys_in(Seed);
    zox_sys_in(FloatHeight);
    zox_sys_out(FloatPulse);
    zox_sys_out(SurfaceProbe);
    zox_sys_out(Acceleration3D);
    const float dt = (float) zox_delta_time;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(Gravity3D, gravity);
        zox_sys_i(Seed, seed);
        zox_sys_i(FloatHeight, height);
        zox_sys_o(FloatPulse, pulse);
        zox_sys_o(SurfaceProbe, probes);
        zox_sys_o(Acceleration3D, acceleration);
        const physics_step step = physics3_body_step(world, e);
        if (step.g <= 0) {
            continue;
        }
        const float3 up = physics3_up(gravity->value);
        surface_probe* probe = &probes->value;
        const float off = probe->asks && probe->hit ? height->value - float3_dot(float3_sub(position->value, probe->point), up) : -float_gives;
        *probe = (surface_probe) { .asks = 1, .from = position->value, .to = float3_sub(position->value, float3_scale(up, height->value + float_reach)) };
        const float was = float_closings(pulse->value), beats = dt / float_beat * seed_rangef((uint) seed->value, float_paces.x, float_paces.y);
        pulse->value += beats;
        const float pushed = (float_closings(pulse->value) - was - beats) * float_push / step.g;
        const float lift = pushed + clampf(off, -float_gives, float_gives) * float_spring - float3_dot(velocity->value, up) * float_drag;
        const float3 wander = float3_scale(float_wander(pulse->value, seed->value, up), float_drift);
        const float3 force = float3_add(float3_sub(float3_scale(up, lift), gravity->value), wander);
        acceleration->value = float3_add(acceleration->value, force);
    }
    zox_sys_on_end();
} zoxd_system(float_system);
