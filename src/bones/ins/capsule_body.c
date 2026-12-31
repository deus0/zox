// A chibi body of capsules on a character's skeleton: a big round head, a small body, short limbs with mittens
//  - no voxels or parts: a bone each of the table, capsule meshes its children; the walk, balance and hands work it as any
//    skeleton (doc/modules/bones.md)
//  - the table's in heights: 0 its soles, 1 its head's top, scaled to the height asked for, its owner's middle half way up
//  - left (+x) limbs are in the table, the right ones mirrored
typedef struct {
    const entity* kind;
    byte sided;             // both sides
    float3 joint, middle, half;
} capsule_bone;

static const capsule_bone capsule_bones[] = {
    { &zox_id(BodyChestNode), 0, { 0, 0.36f, 0 }, { 0, 0.36f, 0 }, { 0.13f, 0.1f, 0.12f } },
    { &zox_id(BodyHipsNode), 0, { 0, 0.28f, 0 }, { 0, 0.24f, 0 }, { 0.12f, 0.06f, 0.11f } },
    { &zox_id(BodyHeadNode), 0, { 0, 0.48f, 0 }, { 0, 0.72f, 0 }, { 0.27f, 0.26f, 0.26f } },
    { &zox_id(BodyShoulderNode), 1, { 0.1f, 0.42f, 0 }, { 0.12f, 0.42f, 0 }, { 0.03f, 0.03f, 0.03f } },
    { &zox_id(BodyUpperArmNode), 1, { 0.145f, 0.42f, 0 }, { 0.15f, 0.345f, 0 }, { 0.04f, 0.09f, 0.04f } },
    { &zox_id(BodyForearmNode), 1, { 0.155f, 0.27f, 0 }, { 0.157f, 0.205f, 0 }, { 0.04f, 0.08f, 0.04f } },
    { &zox_id(BodyHandNode), 1, { 0.16f, 0.14f, 0 }, { 0.16f, 0.1f, 0 }, { 0.05f, 0.05f, 0.05f } },
    { &zox_id(BodyThighNode), 1, { 0.07f, 0.235f, 0 }, { 0.07f, 0.19f, 0 }, { 0.055f, 0.07f, 0.055f } },
    { &zox_id(BodyCalfNode), 1, { 0.07f, 0.145f, 0 }, { 0.07f, 0.1f, 0 }, { 0.05f, 0.07f, 0.05f } },
    { &zox_id(BodyFootNode), 1, { 0.07f, 0.055f, 0 }, { 0.07f, 0.05f, 0.03f }, { 0.055f, 0.05f, 0.085f } },
};

// a capsule on a bone: its middle, its length along an axis (0 a ball)
enum { capsule_fur, capsule_pale, capsule_dark, capsule_blush, capsule_leaf };
typedef struct {
    const entity* bone;
    byte sided;
    byte tint;
    byte axis;              // 0 y, 1 z (ahead)
    float3 middle;
    float radius, height;
} capsule_look;

static const capsule_look capsule_looks[] = {
    { &zox_id(BodyChestNode), 0, capsule_fur, 0, { 0, 0.33f, 0 }, 0.14f, 0.36f },
    { &zox_id(BodyChestNode), 0, capsule_pale, 0, { 0, 0.32f, 0.035f }, 0.118f, 0.3f },
    { &zox_id(BodyHipsNode), 0, capsule_fur, 1, { 0, 0.24f, -0.15f }, 0.055f, 0.13f },          // a stub of a tail
    { &zox_id(BodyHeadNode), 0, capsule_fur, 0, { 0, 0.72f, 0 }, 0.265f, 0.53f },
    { &zox_id(BodyHeadNode), 0, capsule_pale, 0, { 0, 0.65f, 0.2f }, 0.1f, 0.2f },              // its muzzle
    { &zox_id(BodyHeadNode), 0, capsule_dark, 0, { 0, 0.69f, 0.295f }, 0.026f, 0.052f },        // its nose
    { &zox_id(BodyHeadNode), 1, capsule_dark, 0, { 0.115f, 0.73f, 0.222f }, 0.03f, 0.09f },     // eyes
    { &zox_id(BodyHeadNode), 1, capsule_blush, 0, { 0.165f, 0.655f, 0.17f }, 0.042f, 0.084f },  // cheeks
    { &zox_id(BodyHeadNode), 1, capsule_fur, 0, { 0.185f, 0.93f, 0 }, 0.08f, 0.16f },           // ears
    { &zox_id(BodyHeadNode), 1, capsule_pale, 0, { 0.187f, 0.93f, 0.032f }, 0.056f, 0.112f },
    { &zox_id(BodyHeadNode), 0, capsule_leaf, 0, { 0, 1.02f, 0 }, 0.016f, 0.12f },              // a sprout on its head
    { &zox_id(BodyHeadNode), 1, capsule_leaf, 0, { 0.04f, 1.09f, 0 }, 0.036f, 0.072f },
    { &zox_id(BodyUpperArmNode), 1, capsule_fur, 0, { 0.15f, 0.345f, 0 }, 0.043f, 0.22f },
    { &zox_id(BodyForearmNode), 1, capsule_fur, 0, { 0.157f, 0.205f, 0 }, 0.04f, 0.2f },
    { &zox_id(BodyHandNode), 1, capsule_pale, 0, { 0.16f, 0.1f, 0 }, 0.052f, 0.11f },
    { &zox_id(BodyThighNode), 1, capsule_fur, 0, { 0.07f, 0.19f, 0 }, 0.056f, 0.18f },
    { &zox_id(BodyCalfNode), 1, capsule_fur, 0, { 0.07f, 0.1f, 0 }, 0.05f, 0.17f },
    { &zox_id(BodyFootNode), 1, capsule_pale, 1, { 0.07f, 0.05f, 0.03f }, 0.05f, 0.17f },
};

// how a body looks: its capsules and what each tint is
typedef struct {
    const capsule_look* looks;
    int count;
    color_rgb tints[5];
} capsule_design;

static inline float3 capsule_side(float3 at, byte right, float height) {
    return float3_scale((float3) { right ? -at.x : at.x, at.y, at.z }, height);
}

static void capsule_look_add(ecs* world, const body_bone_place* bone, const capsule_look* look, byte right, float height, const capsule_design* design) {
    const entity e = spawn_capsule_mesh(world, bone->e, look->radius * height, look->height * height, design->tints[look->tint]);
    zox_setv(e, LocalPosition3D, float3_sub(capsule_side(look->middle, right, height), bone->joint));
    if (look->axis) {
        zox_setv(e, LocalRotation3D, quaternion_from_axis_angle((float3) { 1, 0, 0 }, (float) M_PI / 2));
    }
}

// its skeleton. faceless: its head isn't drawn
static entity spawn_capsule_body_design(ecs* world, entity character, float height, float mass, const capsule_design* design, byte faceless) {
    zox_add(character, SkeletonOwner);
    zox_setv(character, Mass, mass);
    const entity skeleton = spawn_skeleton(world, character);
    body_bone_place bones[2 * sizeof(capsule_bones) / sizeof(*capsule_bones)];
    int count = 0;
    for (size_t k = 0; k < sizeof(capsule_bones) / sizeof(*capsule_bones); k++) {
        const capsule_bone* b = &capsule_bones[k];
        for (byte right = 0; right <= b->sided; right++) {
            bones[count++] = (body_bone_place) { *b->kind, right, capsule_side(b->joint, right, height), capsule_side(b->middle, right, height), float3_scale(b->half, height), 0 };
        }
    }
    body_bones_make(world, character, skeleton, bones, count, height);
    for (int i = 0; i < design->count; i++) {
        const capsule_look* look = &design->looks[i];
        const byte head = *look->bone == zox_id(BodyHeadNode);
        for (byte right = 0; right <= look->sided && !(faceless && head); right++) {
            for (int j = 0; j < count; j++) {
                // a middle bone has both sides of what it has two of
                if (bones[j].kind == *look->bone && (bones[j].right == right || bones[j].joint.x == 0)) {
                    capsule_look_add(world, &bones[j], look, right, height, design);
                }
            }
        }
    }
    return skeleton;
}

// a bear, faceless for one seen through its own eyes (its nose was in the way looking down)
entity spawn_capsule_body(ecs* world, entity character, float height, float mass, color_rgb fur, byte faceless) {
    const capsule_design bear = { capsule_looks, sizeof(capsule_looks) / sizeof(*capsule_looks),
        { fur, { 250, 232, 205 }, { 45, 35, 45 }, { 245, 150, 140 }, { 110, 185, 90 } } };
    return spawn_capsule_body_design(world, character, height, mass, &bear, faceless);
}
