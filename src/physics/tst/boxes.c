// tst: capsule_boxes, a capsule with no terrain on solid boxes (DynamicCollider), at 60, 30 and 10 frames a second
//  - bare capsules: one falls onto a floor, one from high up at 60 metres a second (it doesn't go through), one walks into a
//    wall, one onto a step it can't climb, one walks up a ramp of 25 degrees and one rests on it, none sinks into a box
//  - run: bash bsh/tst.sh capsule_boxes --module physics
static const float zox_tst_cb_radius = 0.25f;
static const float zox_tst_cb_height = 1;

static entity zox_tst_cb_box(ecs* world, float3 position, float4 rotation, float3 half) {
    const entity e = zox_new();
    zox_setv(e, Position3D, position);
    zox_setv(e, Rotation3D, rotation);
    zox_setv(e, Bounds3D, half);
    zox_add(e, DynamicCollider);
    return e;
}

static entity zox_tst_cb_body(ecs* world, float3 position, float fall) {
    const entity e = zox_new();
    zox_setv(e, Position3D, position);
    zox_setv(e, Velocity3D, ((float3) { 0, -fall, 0 }));
    zox_setv(e, Acceleration3D, float3_zero);
    zox_setv(e, Gravity3D, zox_default_gravity);
    zox_setv(e, Grounded, 0);
    zox_add(e, Frictioned);
    spawn_capsule_collider(world, e, zox_tst_cb_radius, zox_tst_cb_height, float3_zero);
    return e;
}

static void zox_tst_cb_step(ecs* world, float seconds, const entity* walkers, int count, float speed) {
    const int frames = (int) (seconds / zox_delta_time + 0.5);
    for (int i = 0; i < frames; i++) {
        for (int j = 0; j < count; j++) {
            zox_setm(walkers[j], Velocity3D, ((float3) { speed, zox_getv(walkers[j], Velocity3D).y, 0 }));
        }
        zox_run(world, zox_id(gravity3_system));
        zox_run(world, zox_id(friction3_system));
        zox_run(world, zox_id(capsule_box_collision_system));
    }
}

static byte zox_tst_capsule_boxes_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_capsule_boxes_check(ecs* world) {
    const float stands = zox_tst_cb_height * 0.5f, slope = 25 * degreesToRadians;
    const float4 tilt = quaternion_from_axis_angle((float3) { 0, 0, 1 }, slope);
    // a floor from x -10 to 10, its top at 0. Each lane along x has its own thing on it
    zox_tst_cb_box(world, (float3) { 0, -0.5f, 0 }, quaternion_identity, (float3) { 10, 0.5f, 10 });
    zox_tst_cb_box(world, (float3) { 2, 1, 2 }, quaternion_identity, (float3) { 0.5f, 1, 0.5f });       // a wall, its side at 1.5
    zox_tst_cb_box(world, (float3) { 2, 0, 4 }, quaternion_identity, (float3) { 0.5f, 0.3f, 0.5f });    // a step, 0.3 high
    zox_tst_cb_box(world, (float3) { 1, 0, 6 }, tilt, (float3) { 4, 0.1f, 0.5f });      // a ramp, up along x
    const int rates[] = { 60, 30, 10 };
    const double previous_dt = zox_delta_time;
    for (int r = 0; r < 3; r++) {
        zox_delta_time = 1.0 / rates[r];
        const entity lands = zox_tst_cb_body(world, (float3) { 0, 2, 0 }, 0);
        const entity thrown = zox_tst_cb_body(world, (float3) { 0, 9, -2 }, 60);
        const entity rests = zox_tst_cb_body(world, (float3) { 2, 1.5f, 6 }, 0);
        const entity walkers[] = { zox_tst_cb_body(world, (float3) { 0, stands, 2 }, 0),
            zox_tst_cb_body(world, (float3) { 0, stands, 4 }, 0), zox_tst_cb_body(world, (float3) { 0, stands, 6 }, 0) };
        zox_tst_cb_step(world, 2, walkers, 3, 2);
        const float3 from = zox_getv(rests, Position3D);
        zox_tst_cb_step(world, 2, walkers, 2, 2);
        const float3 fell = zox_getv(lands, Position3D), fast = zox_getv(thrown, Position3D), rest = zox_getv(rests, Position3D);
        const float3 wall = zox_getv(walkers[0], Position3D), step = zox_getv(walkers[1], Position3D), ramp = zox_getv(walkers[2], Position3D);
        zox_log("[tst] [metric] capsule_boxes: at [%i]fps it stands at [%.3f], thrown [%.3f], by the wall [%.3f], the step [%.3f %.3f], up the ramp [%.2f %.2f], crept [%.4f]",
            rates[r], fell.y, fast.y, wall.x, step.x, step.y, ramp.x, ramp.y, float3_distance(from, rest));
        zox_tst_check(fabsf(fell.y - stands) < 0.01f && zox_getv(lands, Grounded), "at [%i]fps it stands at [%.3f], not [%.3f]", rates[r], fell.y, stands);
        zox_tst_check(fabsf(fast.y - stands) < 0.01f, "at [%i]fps a fast fall ended at [%.3f]", rates[r], fast.y);
        zox_tst_check(fabsf(wall.x - (1.5f - zox_tst_cb_radius)) < 0.02f, "at [%i]fps it's by the wall at [%.3f]", rates[r], wall.x);
        zox_tst_check(step.x < 1.5f && step.y < stands + 0.1f, "at [%i]fps it climbed the step to [%.2f %.2f]", rates[r], step.x, step.y);
        zox_tst_check(ramp.x > 1 && ramp.y > stands + 0.3f, "at [%i]fps it walked the ramp to [%.2f %.2f]", rates[r], ramp.x, ramp.y);
        zox_tst_check(float3_distance(from, rest) < 0.01f && zox_getv(rests, Grounded), "at [%i]fps it crept [%.3f]m on the ramp", rates[r], float3_distance(from, rest));
        const entity bodies[] = { lands, thrown, rests, walkers[0], walkers[1], walkers[2] };
        for (int i = 0; i < 6; i++) {
            zox_delete(bodies[i]);
        }
    }
    zox_delta_time = previous_dt;
}

void zox_tsts_capsule_boxes(void) {
    zox_tst_add("capsule_boxes", zox_tst_capsule_boxes_ready, zox_tst_capsule_boxes_check, 30);
    zox_tst_set_setup("capsule_boxes", NULL, 1);
}
