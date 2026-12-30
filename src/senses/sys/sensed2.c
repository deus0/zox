// sensed_system's 2D twin
void sensed2_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Position2);
    zox_sys_out(Clarity);
    zox_sys_out(SeenAt);
    zox_sys_out(HeardAt);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Position2, position);
        zox_sys_o(Clarity, clarity);
        zox_sys_o(SeenAt, seen_at);
        zox_sys_o(HeardAt, heard_at);
        const entity by = zox_get_link(world, e, SenserLink), of = zox_get_link(world, e, SensedLink);
        if (!zox_valid(by) || !zox_has(by, SightDistance)) {
            zox_delete(e);
            continue;
        }
        const entity terrain = zox_get_link(world, by, TerrainLink);
        sense_got got = { 0 };
        if (zox_valid(of) && !zox_has(of, Dead) && zox_valid(terrain)) {
            const sense_by2 senser = sense_by2_of(world, zox_getv(by, Position2), zox_getv(by, Rotation2), zox_getv(by, SightDistance), zox_getv(by, SightCone),
                zox_getv(by, HearingDistance), terrain);
            const float2 at = zox_getv(of, Position2);
            got = sense2(world, &senser, at, zox_has(of, Velocity2D) ? zox_getv(of, Velocity2D) : float2_zero, zox_has(of, Brightness) ? zox_getv(of, Brightness) : 1);
            if (got.seen > 0 || got.heard > 0) {
                position->value = at;
            }
        }
        keep_sensed(world, e, got, clock_time_of(world, by), clarity, seen_at, heard_at);
    }
    zox_sys_on_end();
} zoxd_system(sensed2_system);
