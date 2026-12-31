// tst: portal_step, one that walks steps up into a wall's portal
//  - a level of boxes: a person's capsule, 1.6 metres high, pushed at a wall with a portal on it, its lower edge 0, 0.3, 0.5 and 0.8 over the floor.
//    It goes through all but the last, higher than it steps (portal_step_up), never far up off its feet
//  - one pushed there that doesn't mean to walk isn't lifted
//  - run: bash bsh/tst.sh portal_step --module portals
#define zox_tst_pst_rise 0.25f       // metres over the lower edge its feet may get

static entity zox_tst_pst_box(ecs* world, float3 at, float3 half) {
    const entity e = zox_new();
    zox_setv(e, Position3D, at);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Bounds3D, half);
    zox_add(e, SolidBox);
    return e;
}

static entity zox_tst_pst_walker(ecs* world, byte walks) {
    const entity e = zox_new();
    zox_setv(e, Position3D, ((float3) { 0, 0.8f, 0 }));
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Bounds3D, ((float3) { 0.3f, 0.8f, 0.15f }));
    zox_setv(e, Velocity3D, float3_zero);
    zox_setv(e, Acceleration3D, float3_zero);
    zox_setv(e, Gravity3D, ((float3) { 0, -9.8f, 0 }));
    zox_setv(e, Grounded, ground_state_grounded);
    zox_add(e, Frictioned);
    if (walks) {
        zox_setv(e, MoveDirection, float3_forward);
    }
    spawn_capsule_collider(world, e, 0.3f, 1.6f, float3_zero);
    return e;
}

static void zox_tst_portal_step_check(ecs* world) {
    const struct { float lip; byte walks, through; } cases[] = { { 0, 1, 1 }, { 0.3f, 1, 1 }, { 0.5f, 1, 1 }, { 0.8f, 1, 0 }, { 0.5f, 0, 0 } };
    const entity boxes[] = { zox_tst_pst_box(world, (float3) { 0, -0.5f, 0 }, (float3) { 20, 0.5f, 20 }), zox_tst_pst_box(world, (float3) { 0, 2, 2.5f }, (float3) { 4, 2, 0.5f }),
        zox_tst_pst_box(world, (float3) { 10, 2, 2.5f }, (float3) { 4, 2, 0.5f }) };
    const double delta = zox_delta_time;
    zox_delta_time = 1.0 / 60;
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        const float4 back = quaternion_from_normal_up((float3) { 0, 0, -1 }, float3_up);
        const entity in = spawn_portal(world, prefab_portal, 0, (float3) { 0, 1 + cases[i].lip, 2 }, back, portal_door_size, color_white, 0);
        const entity out = spawn_portal(world, prefab_portal, 0, (float3) { 10, 1, 2 }, back, portal_door_size, color_white, 0);
        portals_link(world, in, out);
        const entity e = zox_tst_pst_walker(world, cases[i].walks);
        float highest = 0;
        byte through = 0;
        for (int f = 0; f < 150 && !through; f++) {
            zox_getm(e, Acceleration3D)->value.z += 12;
            zox_run(world, zox_id(gravity3_system));
            zox_run(world, zox_id(friction3_system));
            zox_run(world, zox_id(capsule_box_collision_system));
            zox_run(world, zox_id(portal_traverse_system));
            const float3 at = zox_getv(e, Position3D);
            through = at.x > 5;
            highest = through ? highest : fmaxf(highest, at.y - 0.8f);
        }
        zox_log("[tst] an edge [%.2f] up: through [%i], its feet [%.2f] up at most", cases[i].lip, through, highest);
        zox_tst_check(through == cases[i].through, "an edge [%.2f] up, walking [%i]: through [%i]", cases[i].lip, cases[i].walks, through);
        zox_tst_check(highest < (cases[i].through ? cases[i].lip + zox_tst_pst_rise : 0.05f), "an edge [%.2f] up: its feet were [%.2f] up", cases[i].lip, highest);
        zox_delete(e);
        zox_delete(in);
        zox_delete(out);
    }
    zox_delta_time = delta;
    for (int i = 0; i < 3; i++) {
        zox_delete(boxes[i]);
    }
}
