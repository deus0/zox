// tst: walks_into_wall, what stands by itself (Balanced) walking on into a wall is stopped by it, not thrown back: each throw
//  was a shove to its balance and a few of them tipped it over; a crate bounces off
//  - a box a character's size on a floor by a wall (from z 1), pushed at it each frame as its legs do, at 10, 30 and 60 fps
//  - run: bash bsh/tst.sh walks_into_wall
// the fastest it came back off the wall, metres a second
static float zox_tst_walks_into_back(ecs* world, entity terrain, byte balanced, int fps) {
    const zox_tst_tc_body body = { "walker", { 2, zox_tst_limb_floor + 0.45f, 0.4f }, float3_zero, 1, float3_zero, { 0.15f, 0.45f, 0.15f } };
    const entity e = zox_tst_tc_spawn_body(world, terrain, &body);
    zox_set_tag(e, Balanced, balanced);
    const double delta = zox_delta_time;
    zox_delta_time = 1.0 / fps;
    float back = 0;
    for (int f = 0; f < 2 * fps; f++) {
        zox_getm(e, Acceleration3D)->value.z += 10;
        zox_run(world, zox_id(gravity3_system));
        zox_run(world, zox_id(friction3_system));
        zox_run(world, zox_id(terrain_collision_system));
        back = fmaxf(back, -zox_getv(e, Velocity3D).z);
    }
    zox_delta_time = delta;
    zox_tst_check(zox_getv(e, Position3D).z > zox_tst_limb_wall - 0.25f, "at [%i] a second it never got to the wall, at [%.2f]", fps, zox_getv(e, Position3D).z);
    zox_delete(e);
    return back;
}

static void zox_tst_walks_into_check(ecs* world) {
    const int3 chunks[] = { { 0, 0, 0 } };
    const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_limb_is_solid);
    const int rates[] = { 10, 30, 60 };
    for (int r = 0; r < 3; r++) {
        const float stands = zox_tst_walks_into_back(world, terrain, 1, rates[r]);
        const float crate = zox_tst_walks_into_back(world, terrain, 0, rates[r]);
        zox_log("[tst] [metric] walks_into_wall: at [%i] a second it came back at [%.3f] metres a second, a crate at [%.3f]", rates[r], stands, crate);
        zox_tst_check(stands < 0.01f, "at [%i] a second the wall threw it back at [%.3f] metres a second", rates[r], stands);
        zox_tst_check(crate > 0.1f, "at [%i] a second a crate didn't bounce off, [%.3f]", rates[r], crate);
    }
}
