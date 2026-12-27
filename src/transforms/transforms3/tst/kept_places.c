// tst: transform3_kept_places, what a parent does and doesn't give what's under it
//  - under one that isn't placed (DisableTransform, a terrain's chunk) it keeps its own place
//  - one with no scale passes its parent's on, its own matrix not scaled (a 3D text's mesh is in metres already)
//  - a parent's own scale is the one, not another kind from further up (an arm made longer, its bones after it)
static entity zox_tst_kept_one(ecs* world, entity parent, float3 place) {
    const entity e = zox_new();
    zox_setv(e, Position3D, place);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, TransformMatrix, float4x4_identity);
    if (parent) {
        zox_setv(e, LocalPosition3D, place);
        zox_set_parent_non_fragment(world, e, parent);
    }
    return e;
}

static void zox_tst_transform3_kept_places_check(ecs* world) {
    const entity chunk = zox_tst_kept_one(world, 0, (float3) { 100, 0, 0 });
    zox_add(chunk, DisableTransform);
    const entity in_chunk = zox_tst_kept_one(world, chunk, float3_up);

    const entity root = zox_tst_kept_one(world, 0, (float3) { 10, 0, 0 });
    zox_setv(root, Scale3, ((float3) { 2, 4, 2 }));
    const entity text = zox_tst_kept_one(world, root, float3_up);
    const entity letter = zox_tst_kept_one(world, text, float3_up);

    const entity wrist = zox_tst_kept_one(world, root, float3_up);
    zox_setv(wrist, Scale1, 1);
    zox_setv(wrist, LocalScale1, 0.25f);
    const entity finger = zox_tst_kept_one(world, wrist, float3_up);

    zox_run(world, zox_id(root_place3_system));
    zox_run(world, zox_id(transform_matrix_system));

    zox_tst_check(float3_equals(zox_getv(in_chunk, Position3D), float3_up), "what's under a parent that isn't placed was moved by it");
    zox_tst_check(zox_tst_transform3_near(zox_getv(letter, Position3D), ((float3) { 10, 8, 0 })), "a parent's scale wasn't passed on");
    zox_tst_check(zox_tst_transform3_near(float4_xyz(zox_getv(text, TransformMatrix).y), float3_up), "a matrix has a scale its thing hasn't");
    zox_tst_check(zox_tst_transform3_near(zox_getv(finger, Position3D), ((float3) { 10, 5, 0 })), "it was placed by a scale from past its parent");
    zox_delete(chunk);
    zox_delete(root);
}
