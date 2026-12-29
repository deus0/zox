// A body's weight, from its parts: each bone's Mass its part's voxels, each joint's JointLoad all that hangs from it
#define bone_density 1000.0f    // kg a cubic metre: bodies are about water's

// voxels each bone's part has: the body's BoneNode (each voxel's entry + 1) to its entries' bones (CombineBones), a
//  closed node a whole cube of them
static void bone_voxels_count(const BoneNode* node, const CombineBones* table, byte depth, byte max_depth, uint* counts) {
    if (has_children_BoneNode(node)) {
        const BoneNode* kids = get_children_BoneNode(node);
        for (byte i = 0; i < octree_length; i++) {
            bone_voxels_count(&kids[i], table, depth + 1, max_depth, counts);
        }
        return;
    }
    if (node->value && node->value - 1 < table->length && table->value[node->value - 1] < zox_bones_max) {
        counts[table->value[node->value - 1]] += 1u << (3 * (max_depth - depth));
    }
}

// a skeleton's bones weighed by their parts' voxels (each a voxel of water), its Mass their sum: 0 until its body's
//  voxels are combined (it waits)
void body_weigh(ecs* world, entity skeleton, const BoneLinks* bones, Mass* total) {
    const entity owner = zox_get_parent(world, skeleton);
    const entity vox = get_skeleton_vox(world, skeleton);
    if (!zox_valid(vox) || !zox_has(vox, BoneNode) || !zox_has(vox, CombineBones) || !zox_has(owner, BlockScale)) {
        return;
    }
    uint counts[zox_bones_max] = { 0 };
    bone_voxels_count(zox_get(vox, BoneNode), zox_get(vox, CombineBones), 0, zox_getv(vox, NodeDepth), counts);
    const float side = zox_getv(owner, BlockScale) * (zox_has(owner, Scale1) ? zox_getv(owner, Scale1) : 1);
    const float voxel = side * side * side * bone_density;
    for (int i = 0; i < bones->length && i < zox_bones_max; i++) {
        if (zox_valid(bones->value[i]) && zox_has(bones->value[i], Mass)) {
            zox_setm(bones->value[i], Mass, 0);
        }
    }
    total->value = 0;
    for (int i = 0; i < bones->length && i < zox_bones_max; i++) {
        if (zox_valid(bones->value[i]) && zox_has(bones->value[i], Mass)) {
            zox_getm(bones->value[i], Mass)->value += counts[i] * voxel;
            total->value += counts[i] * voxel;
        }
    }
    zox_setv(owner, Mass, total->value);    // what loose bodies feel of it (physics3/loose3)
}

// what each joint carries: every bone's weight on the joints above it, straight as they rest (BonePosition, BoneCentre)
//  - a bone with no voxels (a fixture's, a body of capsules) weighs its box's
//  - and how far its limbs go from its skeleton's place, held straight out
void body_loads(ecs* world, entity skeleton, const BoneLinks* bones) {
    if (bones->length > zox_bones_max) {
        zox_loge("[%s] has [%i] bones, only [%i] of them move by their muscles", zox_getn(skeleton), bones->length, zox_bones_max);
    }
    int legs = 0;
    for (int i = 0; i < bones->length; i++) {
        legs += zox_valid(bones->value[i]) && zox_has(bones->value[i], ThighBone);
    }
    if (legs > walk_legs_max) {
        zox_loge("[%s] has [%i] legs, only [%i] of them step", zox_getn(skeleton), legs, walk_legs_max);
    }
    joint_load loads[zox_bones_max] = { 0 };
    const int count = int_min(bones->length, zox_bones_max);
    for (int i = 0; i < count; i++) {
        const entity bone = bones->value[i];
        if (!zox_valid(bone) || !zox_has(bone, BoneSize) || !zox_has(bone, BoneCentre)) {
            continue;
        }
        const float scale = zox_has(bone, Scale1) ? zox_getv(bone, Scale1) : 1;
        const float3 half = float3_scale(zox_getv(bone, BoneSize), scale), middle = zox_getv(bone, BoneCentre);
        const float weighed = zox_has(bone, Mass) ? zox_getv(bone, Mass) : 0;
        const float mass = weighed > 0 ? weighed : 8 * half.x * half.y * half.z * bone_density;
        const float own = mass * float3_dot(half, half) / 3;
        entity joint = bone;
        for (int depth = 0; depth < count && zox_valid(joint) && zox_has(joint, BonePosition); depth++) {
            int k = 0;
            while (k < count && bones->value[k] != joint) {
                k++;
            }
            if (k < count) {
                const float3 off = float3_scale(float3_sub(middle, zox_getv(joint, BonePosition)), scale);
                loads[k].mass += mass;
                loads[k].inertia += own + mass * float3_dot(off, off);
                loads[k].centre = float3_add(loads[k].centre, float3_scale(off, mass));
            }
            joint = zox_get_parent(world, joint);
        }
    }
    float reach = 0;
    for (int i = 0; i < count; i++) {
        const entity bone = bones->value[i];
        if (!zox_valid(bone) || !zox_has(bone, BonePosition) || !zox_has(bone, BoneSize)) {
            continue;
        }
        float out = 2 * float3_length(zox_getv(bone, BoneSize));
        entity joint = bone;
        for (int depth = 0; depth < count && zox_valid(joint) && zox_has(joint, LocalPosition3D) && joint != skeleton; depth++) {
            out += float3_length(zox_getv(joint, LocalPosition3D));
            joint = zox_get_parent(world, joint);
        }
        reach = fmaxf(reach, out * (zox_has(bone, Scale1) ? zox_getv(bone, Scale1) : 1));
    }
    zox_getm(skeleton, BoneGround)->value.reach = reach;
    for (int i = 0; i < count; i++) {
        if (zox_valid(bones->value[i]) && zox_has(bones->value[i], JointLoad)) {
            loads[i].centre = loads[i].mass > 0 ? float3_scale(loads[i].centre, 1 / loads[i].mass) : float3_zero;
            zox_setm(bones->value[i], JointLoad, loads[i]);
        }
    }
}
