// a sun goes round its realm's terrain, once in its DayLength by its realm's clock: where it is now (Position3D)
//  - everything lit by it reads the way to it from there (realm_sky_light), so it can be moved by anything else too
void sun_orbit_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in_up(ClockTime);
    zox_sys_in(DayLength);
    zox_sys_in(DayStart);
    zox_sys_in(OrbitRadius);
    zox_sys_in(OrbitTilt);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(DayLength, length);
        zox_sys_i(DayStart, start);
        zox_sys_i(OrbitRadius, radius);
        zox_sys_i(OrbitTilt, tilt);
        zox_sys_o(Position3D, position);
        position->value = orbit_position_at(sun_time_of_day(up_ClockTime->value, length->value, start->value), radius->value, tilt->value);
    }
    zox_sys_on_end();
} zoxd_system(sun_orbit_system);
