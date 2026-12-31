// tst: poly_ways, a capsule that walks goes the way it's pushed whatever way the ground slopes, and stays on it, its frames run here
//  - across a 25 degree slope every 45 degrees round: under half a degree off its way, on the ground each frame
//  - over a crest it's kept down to the far side; thrown up at 3 metres a second it leaves
//  - at 60, 30 and 15 frames a second
//  - run: bash bsh/tst.sh poly_ways --module terrains
static void zox_tst_poly_ways_frame(ecs* world, entity body, float3 way) {
    const float3 velocity = zox_getv(body, Velocity3D);
    zox_setv(body, Velocity3D, ((float3) { way.x, velocity.y, way.z }));
    zox_run(world, zox_id(gravity3_system));
    zox_run(world, zox_id(friction3_system));
    zox_run(world, zox_id(poly_capsule_collision_system));
}

static void zox_tst_poly_ways_slope(ecs* world, float fps) {
    for (int i = 0; i < 8; i++) {
        const float turn = i * (float) M_PI / 4;
        const float3 way = { sinf(turn) * 3, 0, cosf(turn) * 3 };
        const entity body = zox_tst_capsule_slope(world, tanf(25 * (float) M_PI / 180));
        for (int f = 0; f < fps * 0.5f; f++) {
            zox_tst_poly_ways_frame(world, body, float3_zero);
        }
        const float3 from = zox_getv(body, Position3D);
        int off = 0;
        for (int f = 0; f < fps; f++) {
            zox_tst_poly_ways_frame(world, body, way);
            off += zox_getv(body, Grounded) != ground_state_grounded;
        }
        const float3 went = float3_sub(zox_getv(body, Position3D), from);
        const float aside = atan2f(went.x * way.z - went.z * way.x, went.x * way.x + went.z * way.z) * 180 / (float) M_PI;
        zox_tst_check(fabsf(aside) < 0.5f, "at [%.0f] fps it went [%.2f] degrees off [%i]", fps, aside, i * 45);
        zox_tst_check(!off, "at [%.0f] fps, [%i] degrees round, it was off the ground [%i] frames", fps, i * 45, off);
        zox_delete(zox_get_link(world, body, TerrainLink));
        zox_delete(body);
    }
}

static void zox_tst_poly_ways_crest(ecs* world, float fps, float thrown) {
    float heights[14];      // up 20 degrees to its middle and down again
    for (int k = 0; k < 14; k++) {
        heights[k] = (3 - abs(k % 7 - 3)) * 4 * tanf(20 * (float) M_PI / 180);
    }
    const entity terrain = zox_tst_capsule_terrain(world, (int2) { 6, 1 }, (float2) { 24, 12 }, heights);
    const entity body = zox_tst_capsule_spawn(world, terrain, (float3) { 9, 9 * tanf(20 * (float) M_PI / 180) + 0.95f, 6 });
    for (int f = 0; f < fps * 0.5f; f++) {
        zox_tst_poly_ways_frame(world, body, float3_zero);
    }
    int off = 0;
    if (thrown) {
        zox_setv(body, Velocity3D, ((float3) { 0, thrown, 0 }));
        zox_tst_poly_ways_frame(world, body, float3_zero);
        off = zox_getv(body, Grounded) != ground_state_grounded;
        zox_tst_check(off, "at [%.0f] fps, thrown up at [%.1f], it's held to the ground", fps, thrown);
    } else {
        for (int f = 0; f < fps * 1.2f; f++) {
            zox_tst_poly_ways_frame(world, body, (float3) { 5, 0, 0 });
            off += zox_getv(body, Grounded) != ground_state_grounded;
        }
        zox_tst_check(zox_getv(body, Position3D).x > 13, "at [%.0f] fps it didn't get over the crest", fps);
        zox_tst_check(!off, "at [%.0f] fps it was off the ground [%i] frames over a crest", fps, off);
    }
    zox_delete(terrain);
    zox_delete(body);
}

static void zox_tst_poly_ways_check(ecs* world) {
    const double delta = zox_delta_time;
    const float rates[] = { 60, 30, 15 };
    for (int i = 0; i < 3; i++) {
        zox_delta_time = 1.0 / rates[i];
        zox_tst_poly_ways_slope(world, rates[i]);
        zox_tst_poly_ways_crest(world, rates[i], 0);
        zox_tst_poly_ways_crest(world, rates[i], 3);
    }
    zox_delta_time = delta;
}
