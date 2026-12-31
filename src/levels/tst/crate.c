// tst: level_crate, a loose box in a level of solid ones, no terrain: it falls on the floor and lies there, and through a way in it (ColliderHole)
//  - run: bash bsh/tst.sh level_crate
static byte zox_tst_level_crate_ready(ecs* world) {
    (void) world;
    return 1;
}

static entity zox_tst_level_floor(ecs* world) {
    const entity e = zox_new();
    zox_setv(e, Position3D, ((float3) { 0, -0.25f, 0 }));
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Bounds3D, ((float3) { 5, 0.25f, 5 }));
    zox_add(e, SolidBox);
    return e;
}

static void zox_tst_level_crate_check(ecs* world) {
    const float3 half = { 0.25f, 0.25f, 0.25f };
    const entity floor = zox_tst_level_floor(world), lies = zox_new(), falls = zox_new();
    loose_body_add(world, lies, (float3) { 0, 1, 0 }, half, 6);
    loose_body_add(world, falls, (float3) { 2, 1, 0 }, half, 6);
    zox_setv(falls, ColliderHole, obb_aligned((float3) { 2, 0, 0 }, (float3) { 0.5f, 2, 0.5f }));
    const double delta = zox_delta_time;
    zox_delta_time = 1.0 / 60;
    for (int i = 0; i < 180; i++) {
        zox_run(world, zox_id(loose3_system));
        zox_run(world, zox_id(gravity3_system));
        zox_run(world, zox_id(friction3_system));
        zox_run(world, zox_id(spin3_damped_system));
        zox_run(world, zox_id(loose_box_collision_system));
    }
    zox_delta_time = delta;
    const float y = zox_getv(lies, Position3D).y;
    zox_tst_check(fabsf(y - half.y) < 0.01f, "it lies with its middle at [%f], expected [%f]", y, half.y);
    zox_tst_check(float3_length(zox_getv(lies, Velocity3D)) < 0.05f, "it hasn't come to rest");
    zox_tst_check(zox_getv(falls, Position3D).y < -1, "the one over a way through the floor is at [%f], it didn't fall", zox_getv(falls, Position3D).y);
    zox_delete(lies);
    zox_delete(falls);
    zox_delete(floor);
}
