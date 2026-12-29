// Bends a shoulder's arm to its IKTarget, by IKWeight, over its animation (swing, raise)
//  - the shoulder turns the upper arm (the shoulder to the elbow), a collarbone a third of it and its ball the rest (arm_ball);
//    the elbow (the hand's parent) the lower
//  - it asks for turns within their joints (bone_pose_set), a near body's muscles take the arm there (muscles/)
//  - lengths from the bones' world positions (they don't change as they turn), directions at rest from their local
//    positions, so any scale works; bones between the shoulder and elbow are taken at rest
//  - the elbow bends toward IKPole (a swing's: under the view), else down, back and out from the body, from the chest's facing
//  - a target past the arm's reach moves the shoulder after it (ik_shoulder_reach), as a person's shrugs reaching up
//    and pushes out reaching out: the arm alone fell short up and out (its rest place kept, RestPosition3D)
//  - with IKTargetRotation the hand turns to it too (XR: the body's hand matches the real one, ik_hand_rest_to_target)
//  - weight 0: the elbow and hand ease back straight, the shoulder is left to its animation; a hanging hand holding an
//    item is turned to carry it (ik_hand_rest)
//  - by skeleton, as what comes after it (bone_bodies_system): one worker does both with no merge
//  - runs after physics and the drivers (zoxp_locals), before the hierarchy: the bones' world positions are its
//    last frame's, carried to where the body is now (skeleton_now), so a moving body's hand stays on its target
#define ik_elbow_return_rate 18.0f
#define ik_forearm_twist 0.5f       // of the hand's twist about the forearm, the forearm's
#define ik_twist_most 4.0f           // radians a hand's twist goes on to before it's taken the other way round
#define ik_shoulder_reach 0.3f      // of the arm's reach, the shoulder moving after a target past it (a shrug, a push)
#define ik_arm_tries 5              // its shoulder moved and its wrist turned each move the other: the times it is found again

// the hand at rest onto its target's turn (a controller's, a fist's): its fingers along the target's forward (-z), its
//  thumb up (+y), the palm in (the handshake grip). A hand rests in the anatomical position: fingers down its length
//  (-y), its palm ahead (+z, it's thinnest along z), its thumb out from the body (the right hand's -x, the left's +x);
//  a left hand is a right's mirror, so its side picks its thumb (right: 1 for the right hand, on -x)
//  - it took +z for the thumb, the same for both hands: a fist's palm faced up, a held block sat on its back
static inline float4 ik_hand_rest_to_target(byte right) {
    const float3 thumb = { right ? -1 : 1, 0, 0 };
    return ik_turn_to((float3) { 0, -1, 0 }, thumb, (float3) { 0, 0, -1 }, float3_up);
}

// a hand's turn out of the ik: straight, or carrying an item its palm in and thumb ahead, as an arm hangs, so the item
//  points ahead, not out to its side
static inline float4 ik_hand_rest(ecs* world, entity shoulder) {
    return arm_carries(world, shoulder) ? ik_turn_to(float3_down, float3_left, float3_down, float3_forward) :
        quaternion_identity;
}

// q's twist about axis, on from what it was: past half a turn it goes on round, a share of it would jump to the other side
static float ik_twist_on(float4 q, float3 axis, float was) {
    const float twist = quaternion_twist_angle(q, axis);
    const float round = twist + (twist < was ? 2 : -2) * (float) M_PI;
    return fabsf(round - was) < fabsf(twist - was) && fabsf(round) < ik_twist_most ? round : twist;
}

// an arm's turns that bring its hand to a point: its collarbone's (without one its shoulder's the upper arm's), its upper
//  arm's, its forearm's and its hand's, each within its joint. `hand` the turn its hand's to have in the world, NULL any
typedef struct {
    float4 collar, upper, forearm, hand;
    float4 hand_world;
    float short_of;         // metres the point's past its reach
} ik_arm_turns;

static ik_arm_turns ik_arm_solve(ecs* world, const ik_arm* arm, ik_arm_bend bend, entity ball, float3 target, const float4* hand, byte held) {
    const byte elbow_index = arm->length - 2;
    const entity elbow = arm->bones[elbow_index];
    ik_arm_turns turns = { quaternion_identity, ik_arm_upper(&bend, target), quaternion_identity, quaternion_identity, quaternion_identity, 0 };
    byte turned = 0;        // the bone that turns the upper arm: its shoulder, or its ball past its collarbone
    if (ball) {
        // its collarbone as far as it gives, the arm bent again from where that puts its ball
        turns.collar = arm_collar_turn(world, arm->bones[0], turns.upper);
        const float scale = zox_has(ball, Scale1) ? zox_getv(ball, Scale1) : 1;
        bend.parent = quaternion_rotate(bend.parent, turns.collar);
        bend.shoulder = float3_add(bend.shoulder, float4_rotate_float3(bend.parent, float3_scale(zox_getv(ball, LocalPosition3D), scale)));
        bend.upper = float3_distance(zox_getv(ball, Position3D), zox_getv(elbow, Position3D));
        bend.upper_rest = ik_arm_rest(world, arm, 1, elbow_index);
        turns.upper = ik_arm_upper(&bend, target);
        turned = 1;
    }
    turns.short_of = fmaxf(0, float3_distance(bend.shoulder, target) - (bend.upper + bend.lower) * 0.999f);
    // the elbow's parent in the world: the upper arm turned, then the bones between at their rotations
    float4 elbow_parent = quaternion_rotate(bend.parent, turns.upper);
    for (byte j = turned + 1; j < elbow_index; j++) {
        elbow_parent = quaternion_rotate(elbow_parent, bone_pose(world, arm->bones[j]));
    }
    turns.forearm = quaternion_from_to(bend.lower_rest,
        float4_rotate_float3(quaternion_inverse(elbow_parent), float3_sub(bend.hand_point, bend.elbow_point)));
    if (!hand) {
        return turns;
    }
    // the forearm takes a share of the hand's twist about it (a wrist turning turns the forearm, not the
    //  hand alone), as far as its joint does; turned about its own line the hand stays where it is
    const float4 hand_ik = quaternion_rotate(quaternion_inverse(quaternion_rotate(elbow_parent, turns.forearm)), *hand);
    const float3 along = float3_normalize(bend.lower_rest);
    turns.forearm = quaternion_rotate(turns.forearm, quaternion_from_axis_angle(along,
        ik_twist_on(hand_ik, along, quaternion_twist_angle(bone_pose(world, elbow), along) / ik_forearm_twist) * ik_forearm_twist));
    turns.forearm = held ? turns.forearm : bone_joint_limit(world, elbow, turns.forearm);
    const float4 forearm_world = quaternion_rotate(elbow_parent, turns.forearm);
    const entity tip = arm->bones[arm->length - 1];
    turns.hand = quaternion_rotate(quaternion_inverse(forearm_world), *hand);
    turns.hand = held ? turns.hand : bone_joint_limit(world, tip, turns.hand);
    turns.hand_world = quaternion_rotate(forearm_world, turns.hand);
    return turns;
}

// its palm's middle off its wrist, its own axes (its +z face at rest)
static inline float3 ik_hand_palm(ecs* world, entity hand) {
    if (!zox_has(hand, BoneCentre) || !zox_has(hand, BonePosition)) {
        return float3_zero;
    }
    const float3 middle = float3_sub(zox_getv(hand, BoneCentre), zox_getv(hand, BonePosition));
    return float3_scale(float3_add(middle, (float3) { 0, 0, zox_getv(hand, BoneSize).z }), zox_has(hand, Scale1) ? zox_getv(hand, Scale1) : 1);
}

// one arm, by its shoulder: its wanted turns (bone_pose), all of them over its body as it's asked to be, not as it is
static void arm_ik_solve(ecs* world, entity e, float return_t) {
    const float3 target = zox_getv(e, IKTarget);
    ik_arm arm;
    if (!ik_arm_find(world, e, &arm)) {
        return;
    }
    const entity hand = arm.bones[arm.length - 1], elbow = arm.bones[arm.length - 2];
    const float4 hand_rest = ik_hand_rest(world, e);
    const float w = clampf(zox_getv(e, IKWeight), 0, 1);
    if (w <= 0.001f) {
        if (zox_has(e, RestPosition3D)) {
            zox_setm(e, LocalPosition3D, zox_getv(e, RestPosition3D));
        }
        // straight again, unless the walk swings this arm (it bends the elbow, sys/arm_swing.c)
        if (!(zox_has(e, SwingState) && zox_getv(e, SwingState))) {
            bone_pose_ease(world, elbow, quaternion_identity, return_t);
        }
        bone_pose_ease(world, hand, hand_rest, return_t);
        return;
    }
    const entity skeleton = zox_get_link(world, e, SkeletonLink);
    const skeleton_now now = skeleton_now_get(world, skeleton);
    const entity parent = zox_get_parent(world, e);
    const float4 parent_rotation = zox_valid(parent) && zox_has(parent, Rotation3D) ?
        skeleton_now_bone_rotation(world, &now, skeleton, parent) : skeleton_now_rotation(&now, quaternion_identity);
    // lengths don't change with where it is
    float upper;
    const float reach = ik_arm_length(world, &arm, &upper);
    LocalPosition3D* local = zox_getm(e, LocalPosition3D);
    if (!zox_has(e, RestPosition3D)) {
        zox_setv(e, RestPosition3D, local->value);
    }
    const float3 rest = zox_has(e, RestPosition3D) ? zox_getv(e, RestPosition3D) : local->value;
    // down, back and out from the body: the right shoulder is on -x (parts/sys/bones.c)
    const byte right = rest.x < 0;
    const float3 pole = zox_has(e, IKPole) ? zox_getv(e, IKPole) :
        float4_rotate_float3(parent_rotation, (float3) { right ? -0.5f : 0.5f, -1, -0.6f });
    ik_arm_bend bend = { .shoulder = ik_shoulder_rest_point(world, &now, skeleton, e), .parent = parent_rotation, .upper = upper,
        .lower = reach - upper, .upper_rest = ik_arm_rest(world, &arm, 0, arm.length - 2),
        .lower_rest = ik_arm_rest(world, &arm, arm.length - 2, arm.length - 1), .pole = pole };
    if (bend.upper < 0.0001f || bend.lower < 0.0001f || float3_length(bend.upper_rest) < 0.0001f || float3_length(bend.lower_rest) < 0.0001f) {
        return;
    }
    const byte held = zox_has(e, IKHeld), turns_hand = zox_has(e, IKTargetRotation);
    // the hand's world turn: the target's, its rest down onto the target's forward
    const float4 hand_world = turns_hand ? quaternion_rotate(zox_getv(e, IKTargetRotation), ik_hand_rest_to_target(right)) : quaternion_identity;
    const float3 palm = ik_hand_palm(world, hand);
    const entity ball = arm_ball(world, e);
    // the shoulder at rest, moved after a target past the arm's reach; the wrist moved for its palm to be where it's wanted
    //  though it can't turn as far
    float3 wrist = target, moved = float3_zero;
    ik_arm_turns turns;
    for (byte k = 0; k < ik_arm_tries; k++) {
        ik_arm_bend from = bend;
        from.shoulder = float3_add(bend.shoulder, moved);
        turns = ik_arm_solve(world, &arm, from, ball, wrist, turns_hand ? &hand_world : NULL, held);
        if (turns.short_of > 0) {
            moved = float3_add(moved, float3_scale(float3_normalize(float3_sub(wrist, from.shoulder)), turns.short_of));
            const float far_off = float3_length(moved), most = ik_shoulder_reach * reach;
            moved = far_off > most ? float3_scale(moved, most / far_off) : moved;
        }
        if (turns_hand && !held) {
            wrist = float3_add(target, float3_sub(float4_rotate_float3(hand_world, palm), float4_rotate_float3(turns.hand_world, palm)));
        }
    }
    local->value = float3_add(rest, float4_rotate_float3(quaternion_inverse(parent_rotation), float3_scale(moved, w)));
    // blended from the walk's bend, as the shoulder's (from straight it snapped straight as it was let go)
    const float4 elbow_from = held ? quaternion_identity : bone_pose(world, elbow);
    if (ball) {
        bone_pose_ease(world, e, turns.collar, w);
        bone_pose_ease(world, ball, turns.upper, w);
    } else {
        bone_pose_ease(world, e, turns.upper, w);
    }
    bone_pose_set(world, elbow, quaternion_normalize2(quaternion_slerp(elbow_from, turns.forearm, w)));
    if (turns_hand) {
        bone_pose_set(world, hand, quaternion_normalize2(quaternion_slerp(hand_rest, turns.hand, w)));
    }
}

void arm_ik_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const float delta = zox_delta_time < 0.1f ? zox_delta_time : 0.1f;
    const float return_t = 1.0f - expf(-ik_elbow_return_rate * delta);
    zox_sys_begin();
    zox_sys_in(BoneLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(BoneLinks, bones);
        for (int j = 0; j < bones->length; j++) {
            const entity e = bones->value[j];
            if (zox_valid(e) && zox_has(e, ShoulderBone) && zox_has(e, IKTarget) && zox_has(e, IKWeight)) {
                arm_ik_solve(world, e, return_t);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(arm_ik_system);
