// How a skinned body's bones are drawn (bone.vert's bone_rows)
//  - a part the eyes are in isn't drawn: a headset's head is ahead of its body's, which its muscles turn after it, and saw into its
//    own hat (tst xr_lean). It's any body's part and any camera's eyes, by where they are alone (tst bone_round_eyes)
#define bone_eyes_near 0.015f       // metres round a part: the eyes' near plane sees in before they're in

// how far in a bone's part a point is, metres, by the least of its axes (under 0: out of it). Its box is round its part's middle, turned with it
static inline float bone_depth(ecs* world, entity bone, float3 point, float scale) {
    const float4 rotation = zox_getv(bone, Rotation3D);
    const float3 centre = float3_add(zox_getv(bone, Position3D), float4_rotate_float3(rotation,
        float3_scale(float3_sub(zox_getv(bone, BoneCentre), zox_getv(bone, BonePosition)), scale)));
    const float3 local = float4_rotate_float3(quaternion_inverse(rotation), float3_sub(point, centre));
    const float3 size = float3_scale(zox_getv(bone, BoneSize), scale);
    return fminf(fminf(size.x - fabsf(local.x), size.y - fabsf(local.y)), size.z - fabsf(local.z));
}

static inline byte bone_round_eyes(ecs* world, entity bone, float3 eyes, float scale) {
    return zox_has(bone, BoneSize) && zox_has(bone, BoneCentre) && bone_depth(world, bone, eyes, scale) > -bone_eyes_near;
}

// a bone's matrix as bone.vert takes it: its first 3 rows (columns x y z w), its pivot folded into their w
//  - hidden: all of its part at its pivot, so its faces have no size, and one blended at the joint closes on the joint
static inline void bone_rows(float4x4 m, float3 pivot, byte hidden, float4* rows) {
    const float* c = &m.x.x;
    for (int r = 0; r < 3; r++) {
        rows[r] = hidden ? (float4) { 0, 0, 0, c[12 + r] } :
            (float4) { c[r], c[4 + r], c[8 + r], c[12 + r] - c[r] * pivot.x - c[4 + r] * pivot.y - c[8 + r] * pivot.z };
    }
}

// a bone's rows for the camera that draws now, its body's owner as big as its Scale1
static inline void bone_draw_rows(ecs* world, entity bone, entity owner, float4x4 to_mesh, float4* rows) {
    const float scale = zox_valid(owner) && zox_has(owner, Scale1) ? zox_getv(owner, Scale1) : 1;
    bone_rows(float4x4_multiply(zox_getv(bone, TransformMatrix), to_mesh), zox_getv(bone, BonePosition),
        bone_round_eyes(world, bone, render_camera_position, scale), rows);
}
