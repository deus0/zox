// tst: bone_round_eyes, a body's part the eyes are in isn't drawn, and only that one
//  - two bare bones, turned, each a box off its pivot: with the eyes in the first's box, its corners all come out at its pivot, a
//    size of none. The other's keep their places, and so do the first's once the eyes are out in front of it
//  - run: bash bsh/tst.sh bone_round_eyes
static entity zox_tst_bre_bone(ecs* world, float3 position) {
    const entity e = zox_new();
    const float4 turn = quaternion_from_axis_angle(float3_up, 0.5f);
    zox_setv(e, Position3D, position);
    zox_setv(e, Rotation3D, turn);
    zox_setv(e, TransformMatrix, float4x4_transform(position, turn));
    zox_setv(e, BonePosition, ((float3) { 0, 1, 0 }));
    zox_setv(e, BoneCentre, ((float3) { 0, 1.2f, 0 }));
    zox_setv(e, BoneSize, float3_single(0.2f));
    return e;
}

// how far apart the drawn places of two opposite corners of its box are
static float zox_tst_bre_size(ecs* world, entity bone, float3 eyes) {
    float4 rows[3];
    bone_rows(zox_getv(bone, TransformMatrix), zox_getv(bone, BonePosition), bone_round_eyes(world, bone, eyes, 1), rows);
    const float3 size = zox_getv(bone, BoneSize), centre = zox_getv(bone, BoneCentre);
    const float3 a = float3_sub(centre, size), b = float3_add(centre, size);
    float3 drawn[2];
    for (byte i = 0; i < 2; i++) {
        const float4 p = float4_from_float3(i ? b : a, 1);
        drawn[i] = (float3) { float4_dot(rows[0], p), float4_dot(rows[1], p), float4_dot(rows[2], p) };
    }
    return float3_distance(drawn[0], drawn[1]);
}

static void zox_tst_bone_round_eyes_check(ecs* world) {
    const entity head = zox_tst_bre_bone(world, (float3) { 0, 2, 0 }), chest = zox_tst_bre_bone(world, (float3) { 0, 1, 0 });
    const float whole = 0.4f * sqrtf(3);
    const float3 in = { 0, 2.2f, 0.1f }, out = { 0, 2.2f, 0.5f };
    zox_tst_check(zox_tst_bre_size(world, head, in) < 0.0001f, "the eyes in it, it's drawn [%f] across", zox_tst_bre_size(world, head, in));
    zox_tst_check(fabsf(zox_tst_bre_size(world, chest, in) - whole) < 0.001f, "the eyes in another, it's drawn [%f] across of [%f]",
        zox_tst_bre_size(world, chest, in), whole);
    zox_tst_check(fabsf(zox_tst_bre_size(world, head, out) - whole) < 0.001f, "the eyes out of it, it's drawn [%f] across of [%f]",
        zox_tst_bre_size(world, head, out), whole);
    zox_delete(head);
    zox_delete(chest);
}
