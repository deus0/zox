// Legs reach their feet to IKTarget by IKWeight (two bone ik: the thigh, the calf the knee, the foot the end)
//  - lengths from the bones' world positions (one frame's), directions at rest from their local positions
//  - the knee bends ahead, half way round to the way its foot points; the foot flat on the ground that way (FootFacing,
//    held while it's planted), its toes down as a step lifts and up as it lands
//  - within its joints (doc/design/animations.md): its knee turns about its hinge alone, and a foot its ankle cannot keep
//    flat rolls, its heel up over its toes as its body goes on ahead of it
//  - the weight blends over the walk's swing, all the leg's (its knee and foot too: blended with a straight one the shin
//    flew ahead as a falling body's legs were let go); at 0 the calf and foot ease back straight, unless it swings them
//  - zoxp_locals as arm_ik: after the drivers (sys/feet.c, zoxp_follow), before the hierarchy, from the bones
//    carried to where the body is now (skeleton_now)
#define ik_knee_return_rate 18.0f
#define ik_foot_roll 0.45f     // radians a stepping foot's toes tip
#define ik_roll_steps 6         // a rolling foot moves its shin, which moves its limit: the times it is found again

// a foot down is held there, its ankle where the ik has it (rolled over its toes): its muscles bring it, it stays. Stepping
//  or let go it's its muscles' alone
static void leg_bind(ecs* world, const ik_leg* leg, byte down, float3 ankle) {
    if (zox_has(leg->foot, BoneBound)) {
        zox_setm(leg->foot, BoneBound, ((bone_bound) { .holds = down ? bound_to : bound_free, .place = ankle }));
    }
}

// one leg, by its thigh
static void leg_ik_solve(ecs* world, entity e, float return_t) {
    const IKTarget* target = zox_get(e, IKTarget);
    const IKWeight* weight = zox_get(e, IKWeight);
    const Position3D* position = zox_get(e, Position3D);
    ik_leg leg;
    if (!ik_leg_find(world, e, &leg)) {
        return;
    }
    const byte swung = zox_has(e, SwingState) && zox_getv(e, SwingState);
    const float w = weight->value < 0 ? 0 : (weight->value > 1 ? 1 : weight->value);
    if (w <= 0.001f) {
        leg_bind(world, &leg, 0, float3_zero);
        // straight again, unless the walk swings this leg (it bends the knee, sys/arm_swing.c)
        if (!swung) {
            bone_pose_ease(world, leg.calf, quaternion_identity, return_t);
            bone_pose_ease(world, leg.foot, quaternion_identity, return_t);
        }
        return;
    }
    const entity skeleton = zox_get_link(world, e, SkeletonLink);
    const skeleton_now now = skeleton_now_get(world, skeleton);
    const entity hips = zox_get_parent(world, e);
    const float scale = zox_has(skeleton, Scale1) ? zox_getv(skeleton, Scale1) : 1;
    float3 thigh_point;
    float4 hips_rotation;
    skeleton_now_bone(world, &now, skeleton, hips, &thigh_point, &hips_rotation);
    thigh_point = float3_add(thigh_point, float4_rotate_float3(hips_rotation,
        float3_scale(zox_getv(e, LocalPosition3D), scale)));
    const float a = float3_distance(position->value, zox_getv(leg.calf, Position3D));
    const float b = float3_distance(zox_getv(leg.calf, Position3D), zox_getv(leg.foot, Position3D));
    const float3 upper_rest = zox_getv(leg.calf, LocalPosition3D);
    const float3 lower_rest = zox_getv(leg.foot, LocalPosition3D);
    if (a < 0.0001f || b < 0.0001f || float3_length(upper_rest) < 0.0001f || float3_length(lower_rest) < 0.0001f) {
        return;
    }
    const float3 ahead = float4_rotate_float3(now.now_rotation, (float3) { 0, 0, 1 });
    const float3 faces = zox_has(e, FootFacing) ? zox_getv(e, FootFacing) : ahead;
    const float3 facing = float3_length(faces) > 0.01f ? float3_normalize(faces) : ahead;
    const float4 turned = quaternion_from_to(ahead, facing);
    const float3 up = float4_rotate_float3(quaternion_rotate(turned, now.now_rotation), float3_up);
    // the foot's sole down as its body has it, turned to the way it points: with its body tipped over it (getting up) that levels it
    const float step = zox_has(e, FootStep) ? fmaxf(0, zox_getv(e, FootStep)) : 0;
    const ik_leg_bend bend = { .hip = thigh_point, .hips = hips_rotation, .upper = a, .lower = b, .upper_rest = upper_rest, .lower_rest = lower_rest,
        .pole = float3_normalize(float3_add(ahead, facing)),    // the knee ahead, half way round to its toes
        .foot = quaternion_rotate(quaternion_rotate(turned, now.now_rotation),
            quaternion_from_euler((float3) { ik_foot_roll * sinf(step * 2 * (float) M_PI), 0, 0 })) };
    ik_leg_turns turns = ik_leg_solve(world, &leg, &bend, target->value);
    // past its ankle's limit the foot rolls: the ankle moved over its toes or heel, the leg bent to there again
    for (byte k = 0; k < ik_roll_steps && fabsf(float4_dot(turns.foot_world, bend.foot)) < 0.99999f; k++) {
        turns = ik_leg_solve(world, &leg, &bend, ik_foot_roll_ankle(world, leg.foot, scale, target->value, up, bend.foot, turns.foot_world));
    }
    leg_bind(world, &leg, w >= 1 && step <= 0, turns.ankle);
    bone_pose_ease(world, e, turns.thigh, w);
    bone_pose_set(world, leg.calf, quaternion_normalize2(quaternion_slerp(swung ? bone_pose(world, leg.calf) : quaternion_identity, turns.calf, w)));
    bone_pose_set(world, leg.foot, quaternion_normalize2(quaternion_slerp(swung ? bone_pose(world, leg.foot) : quaternion_identity, turns.foot, w)));
}

void leg_ik_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const float delta = zox_delta_time < 0.1f ? zox_delta_time : 0.1f;
    const float return_t = 1.0f - expf(-ik_knee_return_rate * delta);
    zox_sys_begin();
    zox_sys_in(BoneLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(BoneLinks, bones);
        for (int j = 0; j < bones->length; j++) {
            const entity e = bones->value[j];
            if (zox_valid(e) && zox_has(e, ThighBone) && zox_has(e, IKTarget) && zox_has(e, IKWeight)) {
                leg_ik_solve(world, e, return_t);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(leg_ik_system);
