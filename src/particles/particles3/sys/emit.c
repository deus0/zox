// each emitter lets out ParticleEmitRate a frame: gathered from every table, then spawned in one go (fun/spawn.c)
void particle3d_emit_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    Particle3Emission_array_d* emissions = create_Particle3Emission_array_d(16);
    uint number = 0;
    while (zox_sys_next()) {
        zox_sys_begin();
        zox_sys_in(Position3D);
        zox_sys_in(ParticleEmitRate);
        zox_sys_in(Bounds3D);
        zox_sys_in(Color);
        zox_sys_in(Brightness);
        for (int i = 0; i < it->count; i++, number++) {
            zox_sys_e();
            zox_sys_i(Position3D, position);
            zox_sys_i(ParticleEmitRate, rate);
            zox_sys_i(Bounds3D, bounds);
            zox_sys_i(Color, colorr);
            zox_sys_i(Brightness, brightness);
            if (rate->value <= 0) {
                continue;
            }
            Particle3Emission emission = get_particle3_emission(world, e, number);
            emission.count = rate->value;
            emission.position = position->value;
            emission.bounds = float3_scale(bounds->value, 0.5f);
            emission.acceleration = (float3) { 0.4f, 0.8f, 0.4f };
            emission.color = colorr->value;
            emission.fade = 0.2f;
            emission.brightness = brightness->value;
            Particle3Emission_array_d_add(emissions, emission);
        }
    }
    spawn_particle3_emissions(world, emissions);
    dispose_Particle3Emission_array_d(emissions);
    zox_sys_on_end();
} zoxd_system(particle3d_emit_system);
