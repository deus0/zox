// a streamer: an emitter (ParticleStreamer) letting out ParticleEmitRate a second, not a frame: in its parent's Color
//  (a shot's, a burn's skill's: an instance's copy of its prefab's streamer, made in a system, can't be coloured
//  then), its own a tint of it (white: as it is), or just its own without one; as big and as bright as it (LocalScale1, Brightness: past
//  1 they glow); each living ParticleLife, in its Bounds3D (half extents), falling by its Gravity3D (up rises)
//  - a child, it follows its parent (a projectile's trail, a burn's flames)
//  - how many a frame from the time (its rate's whole steps passed), no carried part kept
void particle3_stream_system(iter* it) {
    zox_sys_on_begin();
    init_delta_time();
    const double now = zox_current_time;
    const double before = now - (delta_time > 0.1 ? 0.1 : delta_time);
    zox_sys_world2();
    Particle3Emission_array_d* emissions = create_Particle3Emission_array_d(16);
    uint number = 0;
    while (zox_sys_next()) {
        zox_sys_begin();
        zox_sys_in(Position3D);
        zox_sys_in(Bounds3D);
        zox_sys_in(Color);
        zox_sys_in(ParticleEmitRate);
        zox_sys_in(ParticleLife);
        zox_sys_in(Gravity3D);
        zox_sys_in(Brightness);
        zox_sys_in(LocalScale1);
        for (int i = 0; i < it->count; i++, number++) {
            zox_sys_e();
            zox_sys_i(Position3D, position);
            zox_sys_i(Bounds3D, bounds);
            zox_sys_i(Color, c);
            zox_sys_i(ParticleEmitRate, rate);
            zox_sys_i(ParticleLife, life);
            zox_sys_i(Gravity3D, gravity);
            zox_sys_i(Brightness, brightness);
            zox_sys_i(LocalScale1, scale);
            const double phase = (double) (e % 97) / 97.0;     // each its own offset
            const int count = (int) (floor(now * rate->value + phase) - floor(before * rate->value + phase));
            if (count <= 0) {
                continue;
            }
            const entity parent = zox_get_parent(world, e);
            Particle3Emission emission = get_particle3_emission(world, e, ~number);     // a seed none of the frame's emitters has (emit.c)
            emission.count = count;
            emission.position = position->value;
            emission.bounds = bounds->value;
            emission.color = zox_valid(parent) && zox_has(parent, Color) ? color_tinted(zox_getv(parent, Color), c->value) : c->value;
            emission.velocity = float3_zero;
            emission.spread = (float3) { 0.2f, 0, 0.2f };
            emission.gravity = gravity->value;
            emission.brightness = brightness->value;
            emission.size *= scale->value;
            emission.life = (float2) { life->value * 0.7f, life->value };
            Particle3Emission_array_d_add(emissions, emission);
        }
    }
    spawn_particle3_emissions(world, emissions);
    dispose_Particle3Emission_array_d(emissions);
    zox_sys_on_end();
} zoxd_system(particle3_stream_system);
