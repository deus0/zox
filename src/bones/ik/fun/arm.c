// An arm as the skeleton built it: a shoulder, its ArmBone children down to the HandBone
//  (shoulder -> bicep -> forearm -> hand from parts/sys/character.c, any length works)
typedef struct {
    entity bones[zox_bones_max]; // the shoulder first, the hand last
    byte length;
} ik_arm;

static inline byte ik_arm_find(ecs* world, entity shoulder, ik_arm* arm) {
    arm->length = 0;
    entity e = shoulder;
    while (zox_valid(e) && arm->length < zox_bones_max) {
        arm->bones[arm->length++] = e;
        if (e != shoulder && zox_has(e, HandBone)) {
            return arm->length >= 3;    // a shoulder, an elbow and a hand at least
        }
        entity next = zox_get_child_by_id(world, e, zox_id(HandBone));
        if (!zox_valid(next)) {
            next = zox_get_child_by_id(world, e, zox_id(ArmBone));
        }
        e = next;
    }
    return 0;
}

// a bone's offset from the arm's bone at from, down to the bone at to, in from's space (the bones between at rest)
static inline float3 ik_arm_rest(ecs* world, const ik_arm* arm, byte from, byte to) {
    float3 offset = float3_zero;
    for (byte i = from + 1; i <= to; i++) {
        offset = float3_add(offset, zox_getv(arm->bones[i], LocalPosition3D));
    }
    return offset;
}

// an arm's lengths as it hangs, from its bones as the hierarchy left them (all one frame's): its upper arm's from its
//  shoulder (its collarbone and ball bend apart, a raised arm's elbow is nearer it), its forearm's
static inline float ik_arm_length(ecs* world, const ik_arm* arm, float* upper) {
    const entity elbow = arm->bones[arm->length - 2];
    const float3 place = zox_getv(elbow, Position3D);
    const entity ball = arm_ball(world, arm->bones[0]);
    *upper = float3_distance(zox_getv(arm->bones[0], Position3D), place);
    if (zox_valid(ball)) {
        const float scale = zox_has(ball, Scale1) ? zox_getv(ball, Scale1) : 1;
        const float3 rest = float3_normalize(ik_arm_rest(world, arm, 1, arm->length - 2));
        *upper = float3_length(float3_add(float3_scale(zox_getv(ball, LocalPosition3D), scale),
            float3_scale(rest, float3_distance(zox_getv(ball, Position3D), place))));
    }
    return *upper + float3_distance(place, zox_getv(arm->bones[arm->length - 1], Position3D));
}

// Where the hierarchy put a skeleton's bones (last frame) carried to where its owner is now (moved since by physics):
//  the skeleton's world transform as its owner has it now, over the one its bones were placed under
//  - bones' Position3D and Rotation3D are written by the hierarchy (zoxp_hierarchy), after physics moved
//    the owner: read before it they're a frame behind a moving body (a walking body's hand trailed its target)
typedef struct {
    float3 last_position;
    float4 last_inverse;
    float3 now_position;
    float4 now_rotation;
} skeleton_now;

static inline skeleton_now skeleton_now_get(ecs* world, entity skeleton) {
    skeleton_now s = { float3_zero, quaternion_identity, float3_zero, quaternion_identity };
    if (!zox_valid(skeleton)) {
        return s;
    }
    s.last_position = zox_getv(skeleton, Position3D);
    s.last_inverse = quaternion_inverse(zox_getv(skeleton, Rotation3D));
    s.now_position = s.last_position;
    s.now_rotation = zox_getv(skeleton, Rotation3D);
    const entity owner = zox_get_parent(world, skeleton);
    if (zox_valid(owner) && zox_has(owner, Position3D) && zox_has(owner, Rotation3D)) {
        const float4 owner_rotation = zox_getv(owner, Rotation3D);
        const float3 local = zox_has(skeleton, LocalPosition3D) ? zox_getv(skeleton, LocalPosition3D) : float3_zero;
        s.now_position = float3_add(zox_getv(owner, Position3D), float4_rotate_float3(owner_rotation, local));
        s.now_rotation = zox_has(skeleton, LocalRotation3D) ?
            quaternion_rotate(owner_rotation, zox_getv(skeleton, LocalRotation3D)) : owner_rotation;
    }
    return s;
}

static inline float3 skeleton_now_point(const skeleton_now* s, float3 point) {
    return float3_add(s->now_position, float4_rotate_float3(s->now_rotation,
        float4_rotate_float3(s->last_inverse, float3_sub(point, s->last_position))));
}

static inline float4 skeleton_now_rotation(const skeleton_now* s, float4 rotation) {
    return quaternion_rotate(quaternion_rotate(s->now_rotation, s->last_inverse), rotation);
}

// a bone's world turn now; one on the skeleton itself (the chest) from its wanted turn this frame (bone_pose): a lean or twist
//  asked since the hierarchy placed it (a punch's twist is fast, a frame behind the hand missed its target)
static inline float4 skeleton_now_bone_rotation(ecs* world, const skeleton_now* s, entity skeleton, entity bone) {
    if (zox_get_parent(world, bone) == skeleton && zox_has(bone, LocalRotation3D)) {
        return quaternion_rotate(s->now_rotation, bone_pose(world, bone));
    }
    return skeleton_now_rotation(s, zox_getv(bone, Rotation3D));
}

// and its place now: one on the skeleton itself from its local place this frame, a body bending down fast left its hands
//  4cm behind what they held (tst handling_hold)
static inline float3 skeleton_now_bone_point(ecs* world, const skeleton_now* s, entity skeleton, entity bone) {
    if (zox_get_parent(world, bone) == skeleton && zox_has(bone, LocalPosition3D)) {
        const float scale = zox_has(skeleton, Scale1) ? zox_getv(skeleton, Scale1) : 1;
        return float3_add(s->now_position, float4_rotate_float3(s->now_rotation, float3_scale(zox_getv(bone, LocalPosition3D), scale)));
    }
    return skeleton_now_point(s, zox_getv(bone, Position3D));
}

// a shoulder's place now at rest (RestPosition3D), before a shrug moves it (arm_ik.c): a pose from where it shrugged
//  to chased it on, reaching further each frame (tst held_view)
static inline float3 ik_shoulder_rest_point(ecs* world, const skeleton_now* s, entity skeleton, entity shoulder) {
    const entity parent = zox_get_parent(world, shoulder);
    if (!zox_has(shoulder, RestPosition3D) || !zox_valid(parent) || !zox_has(parent, Position3D)) {
        return skeleton_now_point(s, zox_getv(shoulder, Position3D));
    }
    const float4 parent_rotation = zox_has(parent, Rotation3D) ?
        skeleton_now_bone_rotation(world, s, skeleton, parent) : skeleton_now_rotation(s, quaternion_identity);
    return float3_add(skeleton_now_bone_point(world, s, skeleton, parent),
        float4_rotate_float3(parent_rotation, zox_getv(shoulder, RestPosition3D)));
}

// an arm stretched by k along its length (a stretch arms power's: not normal play, a body's arms are built to its
//  ArmLength): its upper arm lengthened (LocalScale3, its length +y at rest), the bones down to the elbow drawn so
//  (Scale3), the hand kept its size (its LocalScale3 undoes it, its fingers too); k 1 leaves it as built
void ik_arm_stretch(ecs* world, const ik_arm* arm, float k) {
    const float scale = zox_getv(arm->bones[0], Scale1);
    zox_setv(arm->bones[1], LocalScale3, ((float3) { 1, k, 1 }));
    for (byte i = 1; i < arm->length - 1; i++) {
        zox_setv(arm->bones[i], Scale3, ((float3) { scale, scale * k, scale }));
    }
    zox_setv(arm->bones[arm->length - 1], LocalScale3, ((float3) { 1, 1 / k, 1 }));
}

// what an arm's bent from: the bone that turns its upper arm (its place, its parent's turn), its bones' lengths and rest
//  lines, the way its elbow points; where its elbow and hand go
typedef struct {
    float3 shoulder;
    float4 parent;
    float upper, lower;
    float3 upper_rest, lower_rest;
    float3 pole;
    float3 elbow_point, hand_point;
} ik_arm_bend;

// the upper arm's turn on its parent that brings the hand to a target: its rest line onto the shoulder to elbow, and its
//  rest front (+z, the way the forearm folds) to the hand's side of the upper arm: the elbow points to the pole; the shortest
//  turn alone spun the arm about itself, half a turn reaching up (the elbow straight, the arm round the head)
static inline float4 ik_arm_upper(ik_arm_bend* bend, float3 target) {
    ik_two_bone(bend->shoulder, bend->upper, bend->lower, target, bend->pole, &bend->elbow_point, &bend->hand_point);
    const float4 inverse = quaternion_inverse(bend->parent);
    const float3 upper = float4_rotate_float3(inverse, float3_sub(bend->elbow_point, bend->shoulder));
    float3 fold = ik_perpendicular(float4_rotate_float3(inverse, float3_sub(bend->hand_point, bend->elbow_point)), float3_normalize(upper));
    if (float3_length(fold) < 0.001f * bend->lower) {
        fold = float3_scale(float4_rotate_float3(inverse, bend->pole), -1);    // straight: away from the pole
    }
    return ik_turn_to(bend->upper_rest, float3_forward, upper, fold);
}
