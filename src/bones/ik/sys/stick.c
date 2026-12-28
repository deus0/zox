// The right hand on what it leans on (LeanStick: actions/sys/hold.c), whatever its length, its fingers down along it
//  - its foot goes with the left foot (the one across), ahead of it and out to the right: planted as long as that one is,
//    lifted and moved on with it
//  - the hand over it as high as it's long, ahead of the shoulder, some of the way its foot goes
//  - under a swing or a guard, which have the arm (swing.c), it eases off, and back on after
#define stick_ahead 0.34f       // its foot from its body's middle, of the arm's reach
#define stick_out 0.2f          // and out past the shoulder
#define stick_hand_ahead 0.3f   // the hand's
#define stick_hand_goes 0.4f    // of how far its foot goes, the hand's
#define stick_ease 4.0f         // a second, on and off

// the leg across from it: the front left one
static byte stick_leg_find(ecs* world, entity skeleton, ik_leg* leg) {
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    float ahead = -1000;
    byte found = 0;
    for (int j = 0; j < bones->length; j++) {
        const entity e = bones->value[j];
        if (!zox_valid(e) || !zox_has(e, ThighBone) || zox_getv(e, BonePosition).x < 0 || zox_getv(e, BonePosition).z <= ahead) {
            continue;
        }
        found = ik_leg_find(world, e, leg);
        ahead = zox_getv(e, BonePosition).z;
    }
    return found;
}

// the arm's target: its hand over the stick's foot, stick its LeanStick
static void stick_lean_arm(ecs* world, entity e, entity shoulder, IKWeight* weight, const ik_arm* arm, const ik_leg* leg, float2 stick) {
    const skeleton_now now = skeleton_now_get(world, e);
    const float4 body = skeleton_now_rotation(&now, zox_getv(e, Rotation3D));
    const float3 middle = skeleton_now_point(&now, zox_getv(e, Position3D));
    const float3 from = ik_shoulder_rest_point(world, &now, e, shoulder);
    const float3 elbow = zox_getv(arm->bones[arm->length - 2], Position3D);
    const float reach = float3_distance(zox_getv(shoulder, Position3D), elbow) +
        float3_distance(elbow, zox_getv(arm->bones[arm->length - 1], Position3D));
    // the body's space: the left foot's place, its sole's under it
    const float4 inverse = quaternion_inverse(body);
    const float3 side = float4_rotate_float3(inverse, float3_sub(from, middle));
    const float3 foot = float4_rotate_float3(inverse, float3_sub(zox_getv(leg->foot, Position3D), middle));
    const float scale = zox_has(e, Scale1) ? zox_getv(e, Scale1) : 1;
    const float sole = (zox_getv(leg->foot, BonePosition).y - zox_getv(leg->foot, BoneCentre).y + zox_getv(leg->foot, BoneSize).y) * scale;
    const float goes = foot.z - zox_getv(leg->foot, BonePosition).z * scale;
    const float3 end = { side.x - stick_out * reach, foot.y - sole, stick_ahead * reach + goes };
    const float3 grip = { side.x - stick_out * 0.3f * reach, 0, stick_hand_ahead * reach + goes * stick_hand_goes };
    const float across = (grip.x - end.x) * (grip.x - end.x) + (grip.z - end.z) * (grip.z - end.z);
    const float3 hand = { grip.x, end.y + sqrtf(fmaxf(0, stick.x * stick.x - across)), grip.z };
    const float3 line = float3_normalize(float3_sub(end, hand));
    // the hand's middle on its grip, its wrist off it (swing_reach_body)
    const float4 turn = quaternion_rotate(body, ik_turn_to((float3) { 0, 0, -1 }, float3_up, line, float3_forward));
    const entity palm = arm->bones[arm->length - 1];
    const float3 off = float4_rotate_float3(quaternion_rotate(turn, ik_hand_rest_to_target(1)),
        float3_scale(float3_sub(zox_getv(palm, BoneCentre), zox_getv(palm, BonePosition)), scale));
    const float3 wrist = float3_sub(float3_add(middle, float4_rotate_float3(body, hand)), off);
    // over what the arm's swing or guard has it at
    const float held = float_smoothstep(stick.y), was = weight->value;
    weight->value = fmaxf(was, held);
    zox_setm(shoulder, IKTarget, was > 0 ? float3_lerp(zox_getv(shoulder, IKTarget), wrist, held) : wrist);
    zox_set(shoulder, IKTargetRotation, { was > 0 && held < 1 && zox_has(shoulder, IKTargetRotation) ?
        quaternion_normalize2(quaternion_slerp(zox_getv(shoulder, IKTargetRotation), turn, held)) : turn });
    zox_set(shoulder, IKPole, { float4_rotate_float3(body, (float3) { -0.5f, -0.6f, -1 }) });
}

void stick_lean_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const float delta = fminf(zox_delta_time, 0.1f);
    zox_sys_begin();
    zox_sys_out(LeanStick);
    zox_sys_in(RaiseShoulder);
    zox_sys_in(SwingStart);
    zox_sys_in(SwingSpeed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(LeanStick, stick);
        zox_sys_i(RaiseShoulder, raise);
        zox_sys_i(SwingStart, start);
        zox_sys_i(SwingSpeed, speed);
        const entity shoulder = zox_get_link(world, e, ShoulderBoneLink);
        IKWeight* weight = swing_weight_of(world, shoulder);
        ik_arm arm;
        ik_leg leg;
        if (!weight || !ik_arm_find(world, shoulder, &arm) || !stick_leg_find(world, e, &leg)) {
            continue;
        }
        const byte used = raise->value || (start->value > 0 && zox_current_time < start->value + speed->value);
        stick->value.y = clampf(stick->value.y + (used ? -stick_ease : stick_ease) * delta, 0, 1);
        if (!stick->value.y) {
            continue;
        }
        stick_lean_arm(world, e, shoulder, weight, &arm, &leg, stick->value);
    }
    zox_sys_on_end();
} zoxd_system(stick_lean_system);
