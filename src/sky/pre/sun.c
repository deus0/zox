// a sun: a light source in a realm's sky, spawned by its game as the realm generates (its solar step, i.e.
//  zoxel's src/world/sys/solar.c) (doc/features/day_night.md)
//  - it goes round its realm's terrain (sys/orbit.c, OrbitRadius, OrbitTilt), once a day: its realm's clock (ClockTime, it stops while the
//    realm's paused) over its DayLength, from DayStart. Each thing is lit from where it is
//  - its colour high up (ColorRGB), its sunset's low down (SecondaryColorRGB)
entity spawn_prefab_sun(ecs* world) {
    zox_prefab();
    zox_prefab_name("sun");
    zox_add(e, Sun);
    zox_setv(e, DayLength, sun_day_length);
    zox_setv(e, DayStart, sun_day_start);
    zox_setv(e, OrbitRadius, sun_orbit);
    zox_setv(e, OrbitTilt, sun_tilt);
    zox_setv(e, Position3D, orbit_position_at(sun_day_start, sun_orbit, sun_tilt));
    zox_setv(e, ColorRGB, sun_color);
    zox_setv(e, SecondaryColorRGB, sun_color);
    return e;
}

// a realm's sun, its colour low in the sky (sunrise, sunset)
entity spawn_sun(ecs* world, entity realm, color_rgb sunset) {
    zox_instance(prefab_sun);
    zox_name("sun");
    zox_set_parent(world, e, realm);
    zox_setv(e, SecondaryColorRGB, sunset);
    return e;
}
