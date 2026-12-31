// a body's bones made bodies on their joints (Jointed, muscles/sys/bodies.c), its skeleton weighed again (Mass 0: by the
//  bodies system, once its voxels are combined), its feet planted (ik/sys/feet.c)
//  - one being spawned has them from its spawner: bone_bodies_make (ins/body_bones.c)
void bone_bodies_add(ecs* world, entity skeleton) {
    if (zox_valid(skeleton) && zox_has(skeleton, BoneLinks)) {
        const BoneLinks bones = *zox_get(skeleton, BoneLinks);     // the skeleton's tags move it, called with no commands waiting (a test's)
        bone_bodies_make(world, zox_get_parent(world, skeleton), skeleton, &bones);
    }
}

void bone_bodies_remove(ecs* world, entity skeleton) {
    if (!zox_valid(skeleton) || !zox_has(skeleton, BoneLinks)) {
        return;
    }
    balance_release(world, skeleton);
    zox_remove(skeleton, Handling);
    const entity owner = zox_get_parent(world, skeleton);
    if (zox_valid(owner)) {
        zox_remove(owner, GroundPush3D);
        zox_remove(owner, MovePush3D);
    }
    limbs_remove(world, skeleton);
    zox_remove(skeleton, SimulationNear);
    zox_remove(skeleton, PlantFeet);
    zox_setv(skeleton, FeetDrop, 0);
    zox_remove(skeleton, Mass);
    zox_remove(skeleton, MuscleTone);
    zox_remove(skeleton, LimbsRest);
    zox_remove(skeleton, BoneGround);
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (zox_valid(bone)) {
            if (zox_has(bone, FootPlant)) {
                zox_setv(bone, IKWeight, 0);    // the walk's swing has its legs again
                zox_setv(bone, FootStep, 0);
            }
            zox_remove(bone, Jointed);
            zox_remove(bone, Mass);
            zox_remove(bone, Omega3D);
            zox_remove(bone, JointPose);
            zox_remove(bone, JointDrive);
            zox_remove(bone, JointLoad);
            zox_remove(bone, BoneBound);
        }
    }
}

// a character's body limp (dead, playing dead: muscles/sys/bodies.c) or its muscles back
void body_limp(ecs* world, entity character, byte limp) {
    const entity skeleton = get_skeleton(world, character);
    if (!zox_valid(skeleton)) {
        return;
    }
    if (limp) {
        zox_add(skeleton, Limp);
    } else {
        zox_remove(skeleton, Limp);
    }
}
