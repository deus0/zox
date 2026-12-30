// sense_notice_system's 2D twin: a Sensed for each character or thing (Sensable) someone senses and doesn't know of yet
void sense_notice2_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position2);
    zox_sys_in(Rotation2);
    zox_sys_in(SightDistance);
    zox_sys_in(SightCone);
    zox_sys_in(HearingDistance);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position2, position);
        zox_sys_i(Rotation2, rotation);
        zox_sys_i(SightDistance, sight);
        zox_sys_i(SightCone, cone);
        zox_sys_i(HearingDistance, hearing);
        const sense_by2 by = sense_by2_of(world, position->value, rotation->value, sight->value, cone->value, hearing->value, zox_get_link(world, e, TerrainLink));
        if (!zox_valid(by.terrain)) {
            continue;
        }
        const double now = clock_time_of(world, e);
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(Position2);
            zox_sys_in_2(Velocity2D);
            zox_sys_in_2(Brightness);
            for (int j = 0; j < it2.count; j++) {
                const entity e2 = it2.entities[j];
                zox_sys_i_2(Position2, position2);
                if (e2 == e || float2_distance(position2->value, by.position) > float_max(sense_close, float_max(by.sight, by.hearing)) * by.tile ||
                    sense_known(world, e, e2)) {
                    continue;
                }
                const sense_got got = sense2(world, &by, position2->value, Velocity2Ds_2 ? Velocity2Ds_2[j].value : float2_zero,
                    Brightnesss_2 ? Brightnesss_2[j].value : 1);
                if (got.seen > 0 || got.heard > 0) {
                    spawn_sensed2(world, e, e2, position2->value, got, now);
                }
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(sense_notice2_system);
