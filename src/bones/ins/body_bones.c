// A character's skeleton of bones told where they are: a body of capsules' (capsule_body.c), a model's (body_model.c)
typedef struct {
    entity kind;                // BodyThighNode
    byte right;
    float3 joint, middle, half; // metres, from between its soles. left is +x
    entity e;                   // the bone, once it's made
} body_bone_place;

// what the walk, the ik and the balance look for on a bone (as parts/sys/bones.c gives a part's)
static void body_bone_role(ecs* world, entity skeleton, const body_bone_place* b) {
    const entity* role = zox_get(b->kind, BodyBone)->role;
    if (!role) {
        return;
    }
    const entity e = b->e;
    zox_add_id(e, *role);
    if (*role == zox_id(HeadBone)) {
        zox_link(world, skeleton, HeadBoneLink, e);
    } else if (*role == zox_id(HandBone) && b->right) {
        zox_link(world, skeleton, HandBoneLink, e);
    }
    if (*role != zox_id(ShoulderBone) && *role != zox_id(ThighBone)) {
        return;
    }
    zox_setv(e, SwingState, 1);
    zox_setv(e, SwingAngle, 28);
    zox_setv(e, IKTarget, float3_zero);
    zox_setv(e, IKWeight, 0);
    if (*role == zox_id(ShoulderBone)) {
        zox_setv(e, IKTargetRotation, quaternion_identity);
        if (b->right) {
            zox_link(world, skeleton, ShoulderBoneLink, e);
        } else {
            zox_link(world, skeleton, OffShoulderBoneLink, e);
        }
        return;
    }
    zox_setv(e, FootPlant, float3_zero);
    zox_setv(e, FootFacing, float3_zero);
    zox_setv(e, FootStepFrom, float3_zero);
    zox_setv(e, FootLift, 0);
    zox_setv(e, FootGrip, 1);
    zox_setv(e, FootSlide, float3_zero);
    zox_setv(e, FootStep, 0);
}

// a hinge about x, or a ball about its line
static void body_bone_joint(ecs* world, const body_bone_place* b) {
    const BodyBone* kind = zox_get(b->kind, BodyBone);
    if (kind->cone) {
        zox_add_id(b->e, kind->hinge ? zox_id(JointHinge) : zox_id(JointBall));
        zox_setv(b->e, JointAxis, (kind->hinge ? (float3) { 1, 0, 0 } : float3_normalize(float3_sub(b->middle, b->joint))));
        zox_setv(b->e, JointLimits, ((float2) { kind->min, kind->max }));
        zox_setv(b->e, JointCone, kind->cone);
    }
}

// the bone one turns on: its own side's, or the middle's. NULL it's the skeleton's
static body_bone_place* body_bone_under(ecs* world, body_bone_place* bones, int count, const body_bone_place* b) {
    const entity* on = zox_get(b->kind, BodyBone)->on;
    for (int i = 0; on && i < count; i++) {
        if (bones[i].kind == *on && (bones[i].right == b->right || bones[i].joint.x == 0)) {
            return &bones[i];
        }
    }
    return NULL;
}

static void body_bone_make(ecs* world, entity skeleton, BoneLinks* links, body_bone_place* bones, int count, body_bone_place* b, float3 middle) {
    if (b->e) {
        return;
    }
    body_bone_place* under = body_bone_under(world, bones, count, b);
    if (under) {
        body_bone_make(world, skeleton, links, bones, count, under, middle);
    }
    const float3 at = float3_sub(b->joint, middle);
    b->e = spawn_body_bone(world, prefab_bone, skeleton, under ? under->e : skeleton, at, under ? float3_sub(b->joint, under->joint) : at, b->half);
    zox_setv(b->e, BoneCentre, float3_sub(b->middle, middle));
    add_to_BoneLinks(links, b->e);
    body_bone_role(world, skeleton, b);
    body_bone_joint(world, b);
}

// its bones bodies: for one being spawned, its links not to be read yet (its spawner hands them over)
void bone_bodies_make(ecs* world, entity owner, entity skeleton, const BoneLinks* bones) {
    zox_add(skeleton, SimulationNear);
    zox_add(skeleton, PlantFeet);
    zox_setv(skeleton, Mass, 0);
    zox_setv(skeleton, MuscleTone, 1);
    zox_set(skeleton, BoneGround, { { .reach = 0 } });
    // (a body just built has its bones' tags next frame: its limbs are found then, sys/handling.c)
    if (!zox_has(skeleton, Handling)) {
        zox_set(skeleton, Handling, { { 0 } });
    } else {
        zox_getm(skeleton, Handling)->value.limbed = 0;
    }
    if (zox_valid(owner) && !zox_has(owner, Grips3D)) {
        zox_add(owner, Grips3D);
    }
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (zox_valid(bone)) {
            zox_add(bone, Jointed);
            zox_setv(bone, Mass, 0);
            zox_setv(bone, Omega3D, float3_zero);
            zox_setv(bone, JointPose, ((float4) { 0, 0, 0, 0 }));   // as it is, till it's asked for another
            zox_set(bone, JointDrive, { { .pose = { 0, 0, 0, 0 } } });
            zox_set(bone, JointLoad, { { 0 } });
            zox_set(bone, BoneBound, { { .holds = 0 } });
        }
    }
}

// skeleton's, near (its bones bodies, its hands its own) from the start: each after the one it turns on, wherever it's in the list. height: its owner's
//  middle is half way up that
static void body_bones_make(ecs* world, entity character, entity skeleton, body_bone_place* bones, int count, float height) {
    BoneLinks links = { 0 };
    initialize_BoneLinks(&links, 0);
    for (int i = 0; i < count; i++) {
        body_bone_make(world, skeleton, &links, bones, count, &bones[i], (float3) { 0, 0.5f * height, 0 });
    }
    zox_set_ptr(skeleton, BoneLinks, links);
    bone_bodies_make(world, character, skeleton, &links);
    dispose_BoneLinks(&links);
    zox_add(character, SimulationNear);
}
