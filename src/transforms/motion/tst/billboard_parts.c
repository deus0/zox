// tst: billboard_parts, a billboard faces the closest camera under a parent turned another way, what's under it turned with it
static byte zox_tst_billboard_parts_ready(ecs* world) {
    (void) world;
    return 1;
}

static entity zox_tst_billboard_one(ecs* world, float3 place, float4 rotation) {
    const entity e = zox_new();
    zox_setv(e, Position3D, place);
    zox_setv(e, Rotation3D, rotation);
    return e;
}

static void zox_tst_billboard_parts_check(ecs* world) {
    const float4 left = quaternion_from_axis_angle(float3_up, M_PI / 2);
    const entity closest = zox_tst_billboard_one(world, (float3) { 1000, 0, 5 }, left);
    const entity other = zox_tst_billboard_one(world, (float3) { 1000, 0, 50 }, quaternion_identity);
    zox_add(closest, Viewpoint);
    zox_add(other, Viewpoint);
    const entity sign = zox_tst_billboard_one(world, (float3) { 1000, 0, 0 }, quaternion_identity);
    zox_add(sign, ElementBillboard);
    const entity owner = zox_tst_billboard_one(world, (float3) { 1000, -2, 0 }, quaternion_from_axis_angle(float3_right, 1));
    zox_setv(sign, LocalPosition3D, float4_rotate_float3(quaternion_from_axis_angle(float3_right, -1), (float3) { 0, 2, 0 }));
    zox_set_parent_non_fragment(world, sign, owner);
    const entity word = zox_tst_billboard_one(world, float3_zero, quaternion_identity);
    zox_setv(word, LocalPosition3D, float3_right);
    zox_set_parent_non_fragment(world, word, sign);

    zox_run(world, zox_id(billboard_system));
    zox_run(world, zox_id(root_place3_system));
    const float3 at = zox_getv(word, Position3D);
    zox_tst_check(float3_distance(at, (float3) { 1000, 0, -1 }) < 1e-3f, "what's under a billboard is at [%f %f %f], not turned with it", at.x, at.y, at.z);
    const entity all[] = { closest, other, owner };
    for (int i = 0; i < 3; i++) {
        zox_delete(all[i]);
    }
}
