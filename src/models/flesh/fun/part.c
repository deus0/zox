// one part of a grown body: the bones from one joint to the next, whatever body they're of, so a tail or four legs are parts as arms are
//  (doc/plans/bodies_cut.md). Made by itself it's what the whole has there, voxel for voxel: only which voxels are its own changes
//  - a head is one with its neck, hair with what it's on, a waist's lower half with its hips and its upper with its chest
//  - a part ends flat: what's before its joint is of the part it goes on, but hair: it hangs past a neck
typedef struct {
    int on;                     // the part it goes on, by its first bone too, -1 the chest
    float3 at, way;             // its joint, and down its bone from there
} BodyJoint;

typedef struct {
    const ModelLimbs* limbs;
    int* starts;                // each bone's part, by its first bone
    BodyJoint* joints;          // a part's, at its first bone
    int chest;
} BodyParts;

static BodyParts create_body_parts(const ModelLimbs* limbs) {
    BodyParts parts = { limbs, malloc(limbs->length * sizeof(int)), malloc(limbs->length * sizeof(BodyJoint)), 0 };
    int waist = -1;
    for (int i = 0; i < limbs->length; i++) {
        const ModelLimb* limb = &limbs->value[i];
        const byte grown_on = limb->parent < 0 ? body_none : limbs->value[limb->parent].part;
        const byte same = grown_on && (limb->part == grown_on || limb->part == body_hair || limb->part == body_waist || (limb->part == body_head && grown_on == body_neck));
        parts.starts[i] = same ? parts.starts[limb->parent] : i;
        parts.joints[i] = (BodyJoint) { limb->parent < 0 ? -1 : parts.starts[limb->parent], limb->from, float3_normalize(float3_sub(limb->to, limb->from)) };
        parts.chest = limb->part == body_chest ? parts.starts[i] : parts.chest;
        waist = limb->part == body_waist ? i : waist;
    }
    // it's grown from its hips and put together from its chest: what's between is turned round
    for (int part = parts.chest, before = -1; part >= 0;) {
        BodyJoint* joint = &parts.joints[part];
        const int next = joint->on;
        joint->on = before;
        if (before >= 0) {
            joint->at = waist < 0 ? limbs->value[before].from : float3_scale(float3_add(limbs->value[waist].from, limbs->value[waist].to), 0.5f);
            joint->way = float3_normalize(float3_sub(limbs->value[part].from, joint->at));
        }
        before = part;
        part = next;
    }
    return parts;
}

static void dispose_body_parts(BodyParts* parts) {
    free(parts->starts);
    free(parts->joints);
}

// the part of a voxel at p, of a bone
static int body_part_at(const BodyParts* parts, int bone, float3 p) {
    const int part = parts->starts[bone];
    const BodyJoint* joint = &parts->joints[part];
    const byte hair = parts->limbs->value[bone].part == body_hair;
    return !hair && joint->on >= 0 && float3_dot(float3_sub(p, joint->at), joint->way) < 0 ? joint->on : part;
}

// whether a voxel of a bone may be of a part: its own, or one on it, before its joint
static inline byte body_part_may(const BodyParts* parts, int bone, int part) {
    return parts->starts[bone] == part || parts->joints[parts->starts[bone]].on == part;
}

// the part a bone of a kind and side starts, -1 none
static int body_part_find(const BodyParts* parts, byte2 of) {
    for (int i = 0; i < parts->limbs->length; i++) {
        const ModelLimb* limb = &parts->limbs->value[i];
        if (limb->part == of.x && (limb->side == 0 || (limb->side > 0) == of.y)) {
            return parts->starts[i];
        }
    }
    return -1;
}
