static const float zox_tst_capsule_radius = 0.4f;
static const float zox_tst_capsule_height = 1.8f;
static zox_tst_clock zox_tst_capsule_clock;
static entity zox_tst_capsule_body;
static entity zox_tst_capsule_steep;
static entity zox_tst_capsule_island;

static entity zox_tst_capsule_terrain(ecs* world, int2 cells, float2 size, const float* samples) {
    const entity terrain = zox_new();
    PolyHeights heights = { 0 };
    spinlock_init(&heights.lock);
    initialize_PolyHeights(&heights, (cells.x + 1) * (cells.y + 1));
    if (samples) {
        memcpy(heights.value, samples, heights.length * sizeof(float));
    } else {
        poly_height_generate(heights.value, cells, size, 666);
    }
    zox_add(terrain, PolyTerrain);
    zox_setv(terrain, PolyCells, cells);
    zox_setv(terrain, Size2, size);
    zox_setv(terrain, Position3D, float3_zero);
    zox_set_ptr(terrain, PolyHeights, heights);
    dispose_PolyHeights(&heights);
    return terrain;
}

static entity zox_tst_capsule_spawn(ecs* world, entity terrain, float3 position) {
    const entity body = zox_new();
    zox_setv(body, Position3D, position);
    zox_setv(body, Velocity3D, float3_zero);
    zox_setv(body, Acceleration3D, float3_zero);
    zox_setv(body, Gravity3D, zox_default_gravity);
    zox_setv(body, Grounded, 0);
    zox_setv(body, Bounds3D, ((float3) { zox_tst_capsule_radius, zox_tst_capsule_height * 0.5f, zox_tst_capsule_radius }));
    zox_setv(body, Rotation3D, quaternion_identity);
    zox_add(body, Frictioned);
    zox_set_link(world, body, TerrainLink, terrain);

    spawn_capsule_collider(world, body, zox_tst_capsule_radius, zox_tst_capsule_height, float3_zero);
    return body;
}

static byte zox_tst_poly_landed(ecs* world) {
    const float3 position = zox_getv(zox_tst_capsule_body, Position3D);
    const float3 velocity = zox_getv(zox_tst_capsule_body, Velocity3D);
    return zox_getv(zox_tst_capsule_body, Grounded) && fabsf(position.y - 2.9f) < 0.02f && fabsf(velocity.y) < 0.01f;
}

static byte zox_tst_poly_land_ready(ecs* world) {
    if (!zox_tst_capsule_body) {
        if (!zox_tst_clock_prepare(&zox_tst_capsule_clock, zox_tst_physics_dt)) {
            return 0;
        }
        const float heights[] = { 2, 2, 2, 2 };
        const entity terrain = zox_tst_capsule_terrain(world, (int2) { 1, 1 }, (float2) { 8, 8 }, heights);
        zox_tst_capsule_body = zox_tst_capsule_spawn(world, terrain, (float3) { 4, 5, 4 });
        return 0;
    }
    zox_tst_clock_tick(&zox_tst_capsule_clock);
    return zox_tst_poly_landed(world) || zox_tst_physics_done(zox_tst_capsule_clock.time, 3);
}

static void zox_tst_poly_land_check(ecs* world) {
    zox_tst_clock_check(&zox_tst_capsule_clock, "poly_land");
    zox_tst_check(zox_tst_poly_landed(world), "capsule should land at y=2.9 with zero vertical velocity");
    zox_tst_check(zox_log_errors_count == zox_tst_errors_start, "errors logged during poly_land");
}

static entity zox_tst_capsule_slope(ecs* world, float rise) {
    const float heights[] = { 0, 24 * rise, 0, 24 * rise };
    const entity terrain = zox_tst_capsule_terrain(world, (int2) { 1, 1 }, (float2) { 24, 12 }, heights);
    const float x = 12;
    const float centre = x * rise + 0.5f + zox_tst_capsule_radius * sqrtf(1 + rise * rise);
    return zox_tst_capsule_spawn(world, terrain, (float3) { x, centre, 6 });
}

static byte zox_tst_poly_slope_ready(ecs* world) {
    if (!zox_tst_capsule_body) {
        if (!zox_tst_clock_prepare(&zox_tst_capsule_clock, zox_tst_physics_dt)) {
            return 0;
        }
        zox_tst_capsule_body = zox_tst_capsule_slope(world, 1);
        zox_tst_capsule_steep = zox_tst_capsule_slope(world, sqrtf(3));
        return 0;
    }
    zox_tst_clock_tick(&zox_tst_capsule_clock);
    zox_tst_check(!zox_getv(zox_tst_capsule_steep, Grounded), "60-degree slope should never ground the capsule");
    return zox_tst_physics_done(zox_tst_capsule_clock.time, 2);
}

static void zox_tst_poly_slope_check(ecs* world) {
    zox_tst_clock_check(&zox_tst_capsule_clock, "poly_slope");
    const float3 walkable = zox_getv(zox_tst_capsule_body, Position3D);
    const float3 steep = zox_getv(zox_tst_capsule_steep, Position3D);
    zox_tst_check(zox_getv(zox_tst_capsule_body, Grounded) && fabsf(12 - walkable.x) * sqrtf(2) < 0.2f,
        "45-degree slope should ground the capsule with less than 0.2 m of drift (x=%f)", walkable.x);
    zox_tst_check(12 - steep.x > 1, "60-degree slope should slide more than 1 m (x=%f)", steep.x);
    zox_tst_check(zox_log_errors_count == zox_tst_errors_start, "errors logged during poly_slope");
}

static void zox_tst_poly_walk_drive(ecs* world, float speed) {
    const float3 velocity = zox_getv(zox_tst_capsule_body, Velocity3D);
    zox_setv(zox_tst_capsule_body, Velocity3D, ((float3) { speed, velocity.y, 0 }));
}

static byte zox_tst_poly_walk_ready(ecs* world) {
    const int2 cells = { 256, 128 };
    const float2 size = { 256, 128 };
    if (!zox_tst_capsule_body) {
        if (!zox_tst_clock_prepare(&zox_tst_capsule_clock, zox_tst_physics_dt)) {
            return 0;
        }
        zox_tst_capsule_island = zox_tst_capsule_terrain(world, cells, size, NULL);
        const PolyHeights* heights = zox_get(zox_tst_capsule_island, PolyHeights);
        const float y = collider_height_at(heights->value, cells, size, 20, 64);
        zox_tst_capsule_body = zox_tst_capsule_spawn(world, zox_tst_capsule_island, (float3) { 20, y + 0.9f, 64 });
    }
    const double previous_dt = zox_delta_time;
    zox_delta_time = zox_tst_physics_dt;
    while (!zox_tst_physics_done(zox_tst_capsule_clock.time, 10)) {
        zox_tst_clock_tick(&zox_tst_capsule_clock);
        zox_tst_poly_walk_drive(world, zox_tst_physics_done(zox_tst_capsule_clock.time, 5) ? 30 : 6);
        zox_run(world, zox_id(gravity3_system));
        zox_run(world, zox_id(friction3_system));
        zox_run(world, zox_id(poly_capsule_collision_system));
        const float3 position = zox_getv(zox_tst_capsule_body, Position3D);
        const PolyHeights* heights = zox_get(zox_tst_capsule_island, PolyHeights);
        const float surface = collider_height_at(heights->value, cells, size, position.x, position.z);
        zox_tst_check(position.y - 0.9f >= surface - 0.05f, "capsule under the island at frame %i", zox_tst_capsule_clock.frame);
        zox_tst_check(position.x >= 0 && position.x <= size.x && position.z >= 0 && position.z <= size.y,
            "capsule left the island grid at frame %i", zox_tst_capsule_clock.frame);
    }
    zox_delta_time_override_count = 0;
    zox_delta_time_override = 0;
    zox_delta_time = previous_dt;
    return 1;
}

static void zox_tst_poly_walk_check(ecs* world) {
    zox_tst_clock_check(&zox_tst_capsule_clock, "poly_walk");
    zox_tst_check(zox_getv(zox_tst_capsule_body, Position3D).x > 140, "capsule should travel across the island");
    zox_tst_check(zox_log_errors_count == zox_tst_errors_start, "errors logged during poly_walk");
}

// tst: poly_hold, a capsule at rest on a slope stays where it is, whatever the frame rate, and it still walks and slides
//  - bare capsules at 60, 30 and 10 frames a second: 25 degrees, and on a valley's and a ridge's fold of 25 degrees, each
//    within a centimetre over 5 seconds
//  - walked up and down the 25 degrees, and let go on 50, which it slides down
//  - the bug it caught: held, its speed was taken back but not how far gravity had moved it: 5cm a second at 60, 30 at 10
static entity zox_tst_hold_spawn(ecs* world, const float heights[6], float x) {
    const int2 cells = { 2, 1 };
    const float2 size = { 24, 12 };
    const entity terrain = zox_tst_capsule_terrain(world, cells, size, heights);
    return zox_tst_capsule_spawn(world, terrain, (float3) { x, collider_height_at(heights, cells, size, x, 6) + 1, 6 });
}

static void zox_tst_hold_step(ecs* world, float seconds, entity walker, float speed) {
    const int frames = (int) (seconds / zox_delta_time + 0.5);
    for (int i = 0; i < frames; i++) {
        if (walker) {
            zox_setm(walker, Velocity3D, ((float3) { speed, zox_getv(walker, Velocity3D).y, 0 }));
        }
        zox_run(world, zox_id(gravity3_system));
        zox_run(world, zox_id(friction3_system));
        zox_run(world, zox_id(poly_capsule_collision_system));
    }
}

static void zox_tst_poly_hold_check(ecs* world) {
    const float low = 12 * tanf(25 * degreesToRadians), steep = 12 * tanf(50 * degreesToRadians);
    const char* names[] = { "slope", "valley", "ridge" };
    const float grounds[][6] = {
        { 0, low, 2 * low, 0, low, 2 * low }, { low, 0, low, low, 0, low }, { 0, low, 0, 0, low, 0 } };
    const float cliff[] = { 0, steep, 2 * steep, 0, steep, 2 * steep };
    const int rates[] = { 60, 30, 10 };
    const double previous_dt = zox_delta_time;
    for (int r = 0; r < 3; r++) {
        zox_delta_time = 1.0 / rates[r];
        entity bodies[3];
        float3 from[3];
        for (int i = 0; i < 3; i++) {
            bodies[i] = zox_tst_hold_spawn(world, grounds[i], 12);
        }
        zox_tst_hold_step(world, 1, 0, 0);
        for (int i = 0; i < 3; i++) {
            from[i] = zox_getv(bodies[i], Position3D);
        }
        zox_tst_hold_step(world, 5, 0, 0);
        for (int i = 0; i < 3; i++) {
            const float went = float3_distance(from[i], zox_getv(bodies[i], Position3D));
            zox_log("[tst] [metric] poly_hold: [%s] at [%i]fps went [%.4f]m", names[i], rates[r], went);
            zox_tst_check(went < 0.01f && zox_getv(bodies[i], Grounded), "still on the %s at [%i]fps it went [%.3f]m", names[i], rates[r], went);
        }
        for (int way = 1; way >= -1; way -= 2) {
            const float x = zox_getv(bodies[0], Position3D).x;
            zox_tst_hold_step(world, 1, bodies[0], way * 2);
            const float went = (zox_getv(bodies[0], Position3D).x - x) * way;
            zox_tst_check(went > 1 && went < 2.5f, "walked %s at [%i]fps it went [%.2f]m", way > 0 ? "up" : "down", rates[r], went);
        }
        const entity slides = zox_tst_hold_spawn(world, cliff, 12);
        zox_tst_hold_step(world, 2, 0, 0);
        const float slid = 12 - zox_getv(slides, Position3D).x;
        zox_tst_check(slid > 1, "on 50 degrees at [%i]fps it slid [%.2f]m", rates[r], slid);
        zox_delete(slides);
        for (int i = 0; i < 3; i++) {
            zox_delete(bodies[i]);
        }
    }
    zox_delta_time = previous_dt;
}
