// tst: hang_pushed, a tail of three bones behind a leg (HangBone, bones/muscles) under hips, no terrain
//  - still it hangs as it was made; the leg swung back into it pushes it out of its way, and swung ahead again it comes back
//  - one ahead of a leg that's lifted with its knee bent lies along the thigh, no higher
//  - carried ahead it trails behind, less than the air alone would have it: it's heavier than a tentacle
//  - run: bash bsh/tst.sh hang_pushed
#define zox_tst_tail_bones 3
#define zox_tst_tail_length 0.15f
#define zox_tst_tail_behind 0.1f       // the leg's middle to the tail
#define zox_tst_tail_thick 0.06f       // the leg's

typedef struct {
    entity owner, skeleton, thigh, calf, bones[zox_tst_tail_bones];
} zox_tst_tail_body;

static entity zox_tst_tail_bone(ecs* world, const zox_tst_tail_body* b, entity parent, float3 at, float3 local, float3 half) {
    const entity e = spawn_body_bone(world, prefab_bone, b->skeleton, parent, at, local, half);
    zox_setv(e, BoneCentre, float3_sub(at, (float3) { 0, half.y, 0 }));
    zox_add(e, JointBall);
    zox_setv(e, JointAxis, ((float3) { 0, -1, 0 }));
    zox_setv(e, JointLimits, ((float2) { -0.3f, 0.3f }));
    zox_setv(e, JointCone, 1.3f);
    add_to_BoneLinks(zox_getm(b->skeleton, BoneLinks), e);
    return e;
}

// ahead: its middle from the leg's
static zox_tst_tail_body zox_tst_tail_spawn(ecs* world, float ahead) {
    zox_tst_tail_body b = { .owner = zox_new() };
    zox_setv(b.owner, Position3D, float3_zero);
    zox_setv(b.owner, Rotation3D, quaternion_identity);
    zox_setv(b.owner, Velocity3D, float3_zero);
    zox_add(b.owner, SkeletonOwner);
    b.skeleton = spawn_skeleton(world, b.owner);
    const entity hips = spawn_body_bone(world, prefab_bone, b.skeleton, b.skeleton, float3_zero, float3_zero, float3_single(0.1f));
    add_to_BoneLinks(zox_getm(b.skeleton, BoneLinks), hips);
    b.thigh = zox_tst_tail_bone(world, &b, hips, (float3) { 0, -0.1f, 0 }, (float3) { 0, -0.1f, 0 }, (float3) { zox_tst_tail_thick, 0.15f, zox_tst_tail_thick });
    zox_add(b.thigh, ThighBone);
    b.calf = zox_tst_tail_bone(world, &b, b.thigh, (float3) { 0, -0.4f, 0 }, (float3) { 0, -0.3f, 0 }, (float3) { zox_tst_tail_thick, 0.15f, zox_tst_tail_thick });
    zox_tst_tail_bone(world, &b, b.calf, (float3) { 0, -0.7f, 0 }, (float3) { 0, -0.3f, 0 }, (float3) { zox_tst_tail_thick, 0.02f, zox_tst_tail_thick });
    for (byte i = 0; i < zox_tst_tail_bones; i++) {
        const float3 at = { 0, -0.1f - i * zox_tst_tail_length, ahead };
        b.bones[i] = zox_tst_tail_bone(world, &b, i ? b.bones[i - 1] : hips, at, i ? (float3) { 0, -zox_tst_tail_length, 0 } : at,
            (float3) { 0.05f, zox_tst_tail_length * 0.5f, 0.01f });
        zox_add(b.bones[i], HangBone);
    }
    zox_add(b.bones[0], TentacleBone);
    return b;
}

static float3 zox_tst_tail_end(ecs* world, const zox_tst_tail_body* b) {
    const entity e = b->bones[zox_tst_tail_bones - 1];
    return float3_sub(float3_add(zox_getv(e, Position3D), float4_rotate_float3(zox_getv(e, Rotation3D), (float3) { 0, -zox_tst_tail_length, 0 })), zox_getv(b->owner, Position3D));
}

// its leg asked to be turned that far back for a second, all of it carried ahead: the least the tail's end is off the leg
static float zox_tst_tail_run(ecs* world, const zox_tst_tail_body* b, float back, float knee, float speed) {
    const double delta = zox_delta_time;
    zox_delta_time = 1 / 60.0;
    float least = 100;
    for (int i = 0; i < 60; i++) {
        zox_getm(b->owner, Position3D)->value.z += speed * zox_delta_time;
        bone_pose_set(world, b->thigh, quaternion_from_axis_angle(float3_right, back));
        bone_pose_set(world, b->calf, quaternion_from_axis_angle(float3_right, knee));
        zox_run(world, zox_id(bone_bodies_system));
        zox_run(world, zox_id(root_place3_system));
        const float4 turn = zox_getv(b->thigh, Rotation3D);
        const float3 off = float3_sub(float3_add(zox_tst_tail_end(world, b), zox_getv(b->owner, Position3D)), zox_getv(b->thigh, Position3D));
        least = fminf(least, float3_dot(off, float4_rotate_float3(turn, (float3) { 0, 0, -1 })));
    }
    zox_delta_time = delta;
    return least;
}

void zox_tst_hang_pushed_check(ecs* world) {
    const zox_tst_tail_body b = zox_tst_tail_spawn(world, -zox_tst_tail_behind), front = zox_tst_tail_spawn(world, zox_tst_tail_behind);
    zox_run(world, zox_id(root_place3_system));
    bone_bodies_add(world, b.skeleton);
    bone_bodies_add(world, front.skeleton);
    zox_tst_tail_run(world, &front, -0.8f, 1, 0);
    for (byte i = 0; i < zox_tst_tail_bones; i++) {
        const float3 down = float4_rotate_float3(zox_getv(front.bones[i], Rotation3D), (float3) { 0, -1, 0 });
        zox_tst_check(atan2f(down.z, -down.y) < 0.9f, "its leg lifted by 0.8, bone [%i] of one ahead is by [%.2f]", i, atan2f(down.z, -down.y));
    }
    zox_delete(front.owner);
    zox_tst_tail_run(world, &b, 0, 0, 0);
    const float rest = zox_tst_tail_end(world, &b).z;
    zox_tst_check(fabsf(rest + zox_tst_tail_behind) < 0.01f, "still, its end is at [%.3f]", rest);
    const float off = zox_tst_tail_run(world, &b, 0.7f, 0, 0), pushed = zox_tst_tail_end(world, &b).z;
    zox_tst_check(pushed < rest - 0.1f, "its leg back, its end is at [%.3f]", pushed);
    zox_tst_check(off > zox_tst_tail_thick - 0.02f, "it's [%.3f] off the middle of a leg [%.3f] thick", off, zox_tst_tail_thick);
    zox_tst_tail_run(world, &b, 0, 0, 0);
    const float again = zox_tst_tail_end(world, &b).z;
    zox_tst_check(fabsf(again - rest) < 0.02f, "its leg down again, its end is at [%.3f]", again);
    zox_tst_tail_run(world, &b, 0, 0, 1);
    const float trails = zox_tst_tail_end(world, &b).z;
    zox_tst_check(trails < rest - 0.05f && trails > rest - zox_tst_tail_bones * zox_tst_tail_length * 0.8f, "carried ahead, its end is at [%.3f]", trails);
    zox_log("[tst] hang_pushed: its end at [%.3f], pushed [%.3f], again [%.3f], carried [%.3f]", rest, pushed, again, trails);
    zox_delete(b.owner);
}
