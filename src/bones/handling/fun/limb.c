// A limb that takes hold of things: an arm (a shoulder down to its hand, any length), or a body's head without one
#define handling_limbs_most 8
#define handling_reach_share 0.94f      // of an arm's length it holds things at
#define handling_shrug 1.25f            // of it, its shoulder moving after them (ik_shoulder_reach): further it's torn off
#define limb_fingers_aside 0.4f         // of its length to a side: its fingers turn as fast as they do

typedef struct {
    entity root;            // the shoulder or the head: its LimbHold's on it
    entity tip;             // the hand or the head
    byte is_head;
    byte right;             // on -x
    float3 rest;            // its shoulder (a head: its mouth), the body standing straight, the world
    float3 mouth;           // a head's, off its place, the world: it's kept level (sys/head_steady.c)
    float3 shoulder;        // where it is now, bent and leaned (a head: its mouth)
    float length;           // from there to its palm; a head's nothing
    float4 rotation;        // its tip's as it's posed now
    float3 palm;            // its palm's (a mouth's) middle, off its bone's place, the bone's space
    float3 palm_now;        // where that is now, the world
} handling_limb;

static byte limb_get(ecs* world, const skeleton_now* now, entity skeleton, entity root, handling_limb* limb) {
    if (!zox_has(root, LimbHold) || zox_has(root, IKHeld)) {
        return 0;
    }
    ik_arm arm;
    *limb = (handling_limb) { .root = root, .tip = root, .is_head = zox_has(root, HeadBone) };
    if (!limb->is_head) {
        if (!ik_arm_find(world, root, &arm)) {
            return 0;
        }
        limb->tip = arm.bones[arm.length - 1];
        float upper;
        limb->length = ik_arm_length(world, &arm, &upper);
        limb->right = zox_getv(root, LocalPosition3D).x < 0;
    }
    const float scale = zox_has(root, Scale1) ? zox_getv(root, Scale1) : 1;
    // a hand's palm is its +z face at rest, a mouth its head's front
    limb->palm = float3_scale(float3_add(float3_sub(zox_getv(limb->tip, BoneCentre), zox_getv(limb->tip, BonePosition)),
        (float3) { 0, 0, zox_getv(limb->tip, BoneSize).z }), scale);
    const float3 rest = float3_scale(zox_getv(root, BonePosition), scale);
    limb->rest = float3_add(now->now_position, float4_rotate_float3(now->now_rotation, limb->is_head ? float3_add(rest, limb->palm) : rest));
    limb->rotation = skeleton_now_rotation(now, zox_getv(limb->tip, Rotation3D));
    limb->palm_now = float3_add(skeleton_now_point(now, zox_getv(limb->tip, Position3D)), float4_rotate_float3(limb->rotation, limb->palm));
    limb->mouth = limb->is_head ? float4_rotate_float3(now->now_rotation, limb->palm) : float3_zero;
    limb->shoulder = limb->is_head ? limb->palm_now : ik_shoulder_rest_point(world, now, skeleton, root);
    return 1;
}

// a body's limbs, all its arms or its head
static int limbs_get(ecs* world, const skeleton_now* now, entity skeleton, handling_limb* limbs) {
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    int count = 0;
    for (int i = 0; i < bones->length && count < handling_limbs_most; i++) {
        count += zox_valid(bones->value[i]) && limb_get(world, now, skeleton, bones->value[i], &limbs[count]);
    }
    return count;
}

// its bones that can hold things told so, as its body's made near (fun/bodies.c)
void limbs_add(ecs* world, entity skeleton) {
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    byte arms = 0;
    for (int i = 0; i < bones->length; i++) {
        ik_arm arm;
        const entity bone = bones->value[i];
        if (zox_valid(bone) && zox_has(bone, ShoulderBone) && ik_arm_find(world, bone, &arm)) {
            zox_set(bone, LimbHold, { { 0 } });
            zox_set(bone, SurfaceProbe, { { 0 } });
            arms = 1;
        }
    }
    const entity head = zox_get_link(world, skeleton, HeadBoneLink);
    if (!arms && zox_valid(head)) {
        zox_set(head, LimbHold, { { 0 } });
    }
}

void limbs_remove(ecs* world, entity skeleton) {
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (zox_valid(bone) && zox_has(bone, LimbHold)) {
            if (zox_get(bone, LimbHold)->value.blend > 0 && zox_has(bone, IKWeight)) {
                zox_setv(bone, IKWeight, 0);
            }
            zox_remove(bone, LimbHold);
            zox_remove(bone, SurfaceProbe);
        }
    }
}

// the way its fingers point along what it's to touch: the way its arm comes, turned there by no more than `turns`, slower
//  the less its arm comes from a side: straight ahead of its shoulder there is none, and a hair aside turned it right round
static void limb_fingers(const handling_limb* limb, float3 palm, float3 out, float turns, float3* fingers) {
    float3 wanted = physics3_flatten(float3_sub(palm, limb->shoulder), out);
    const float aside = float3_length(wanted);
    float3 now = physics3_flatten(*fingers, out);
    if (float3_length(now) < 0.01f) {
        now = aside > 0.02f ? wanted : physics3_flatten(float3_up, out);
        now = float3_length(now) > 0.01f ? now : physics3_flatten(float3_forward, out);
    }
    now = float3_normalize(now);
    if (aside > 0.0001f) {
        const float angle = atan2f(float3_dot(float3_cross(now, wanted), out), float3_dot(now, wanted));
        const float most = turns * fminf(1, aside / (limb->length * limb_fingers_aside));
        now = float4_rotate_float3(quaternion_from_axis_angle(out, clampf(angle, -most, most)), now);
    }
    *fingers = now;
}

// where a limb's palm goes for a place it's to touch: its wrist's point and its hand's turn, the palm flat on it
static float3 limb_wrist(const handling_limb* limb, float3 palm, float3 out, float3 fingers, float4* turn) {
    *turn = ik_turn_to((float3) { limb->right ? -1 : 1, 0, 0 }, (float3) { 0, 0, -1 }, float3_scale(out, -1), fingers);
    const float4 hand = quaternion_rotate(*turn, ik_hand_rest_to_target(limb->right));
    return float3_sub(palm, float4_rotate_float3(hand, limb->palm));
}
