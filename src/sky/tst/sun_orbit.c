// tst: sun_orbit, a sun is somewhere (Position3D) and what's lit by it is lit from there (sys/orbit.c, sys/camera_sky.c)
//  - a paused realm at noon, two terrains of it, one so far east that the sun stands low in its west, and a camera on each
//  - the sun keeps its distance. With no day it goes round no more: put elsewhere, the light comes from there
//  - /hour takes it to an hour (eve/hour.c)
//  - run: bash bsh/tst.sh sun_orbit
#define tst_sun_orbit_far 50000.0f
static entity tst_sun_orbit_sun, tst_sun_orbit_cameras[2];
static int tst_sun_orbit_frame;
static float3 tst_sun_orbit_ways[3];
static float3 tst_sun_orbit_dusk;
static float tst_sun_orbit_radius;

static byte tst_sun_orbit_ready(ecs* world) {
    const int f = ++tst_sun_orbit_frame;
    zox_tst_progress(f);
    zox_tst_waiting = "the cameras' sun";
    if (f == 1) {
        const entity realm = zox_ins(world, prefab_realm);
        zox_setv(realm, ClockScale, 0);
        zox_setv(realm, ClockTime, (0.5 - sun_day_start) * sun_day_length);
        tst_sun_orbit_sun = spawn_sun(world, realm, sun_color);
        for (int i = 0; i < 2; i++) {
            const entity terrain = zox_new(), e = tst_sun_orbit_cameras[i] = zox_new();
            zox_link(world, terrain, RealmLink, realm);
            zox_setv(terrain, Position3D, ((float3) { i * tst_sun_orbit_far, 0, 0 }));
            zox_add(e, Camera);
            zox_setv(e, SkyTint, float3_one);
            zox_setv(e, SunDirection, float3_up);
            zox_setv(e, SunColor, float3_one);
            zox_link(world, e, TerrainLink, terrain);
        }
    } else if (f == 5) {
        for (int i = 0; i < 2; i++) {
            tst_sun_orbit_ways[i] = zox_getv(tst_sun_orbit_cameras[i], SunDirection);
        }
        tst_sun_orbit_radius = float3_length(zox_getv(tst_sun_orbit_sun, Position3D));
        zox_remove(tst_sun_orbit_sun, DayLength);       // it goes round no more
        zox_setv(tst_sun_orbit_sun, Position3D, ((float3) { 0, 0, 900 }));
    } else if (f == 9) {
        tst_sun_orbit_ways[2] = zox_getv(tst_sun_orbit_cameras[0], SunDirection);
        zox_setv(tst_sun_orbit_sun, DayLength, sun_day_length);
        zox_tst_check(!strcmp(hour_run(world, "25"), hour_usage), "/hour 25 is an hour");
        hour_run(world, "18.5");
    } else if (f == 13) {
        tst_sun_orbit_dusk = zox_getv(tst_sun_orbit_cameras[0], SunDirection);
    }
    return f >= 13;
}

static void tst_sun_orbit_check(ecs* world) {
    (void) world;
    const float3 here = tst_sun_orbit_ways[0], there = tst_sun_orbit_ways[1], moved = tst_sun_orbit_ways[2];
    zox_tst_check(here.y > 0.8f && fabsf(here.x) < 0.01f, "at noon the sun isn't high over its terrain [%.2f %.2f]", here.x, here.y);
    zox_tst_check(there.x < -0.9f && there.y > 0 && there.y < 0.4f, "from a terrain far east it isn't low in the west [%.2f %.2f]", there.x, there.y);
    zox_tst_check(fabsf(tst_sun_orbit_radius - sun_orbit) < 1, "the sun is [%.1f] away", tst_sun_orbit_radius);
    zox_tst_check(tst_sun_orbit_dusk.x < -0.9f && tst_sun_orbit_dusk.y < 0 && tst_sun_orbit_dusk.y > -0.3f, "at /hour 18.5 it has not just set in the west [%.2f %.2f]",
        tst_sun_orbit_dusk.x, tst_sun_orbit_dusk.y);
    zox_tst_check(moved.z > 0.99f, "moved, its light doesn't come from where it is [%.2f]", moved.z);
}
