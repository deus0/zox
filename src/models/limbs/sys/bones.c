// a grown model's skeleton: a bone a piece that has its own (CombineBones), on a ball joint along it
//  - its owner's core (CoreLink) shows in the first of them
//  - it bends in the wind (BoneSway): a trunk hardly, twigs most
//  - one that hangs (a ring's) is a tentacle: soft joints, it trails once its body's near (bones/muscles)

static void limb_bones_spawn(ecs* world, entity owner, entity model) {
    const ModelLimbs* limbs = zox_get(model, ModelLimbs);
    const CombineBones* places = zox_get(model, CombineBones);
    const float scale = zox_getv(model, BlockScale);
    const float3 half = calculate_vox_bounds(zox_getv(model, ChunkSize), scale);
    const entity skeleton = spawn_skeleton(world, owner);
    BoneLinks links = { 0 };
    float3 pivots[zox_bones_max];
    for (int i = 0; i < limbs->length; i++) {
        const ModelLimb* limb = &limbs->value[i];
        const int place = places->value[i];
        if (place != links.length) {
            continue;       // it moves with a piece before it
        }
        const byte above = limb->parent < 0 ? 0 : places->value[limb->parent];
        pivots[place] = float3_sub(float3_scale(limb->from, scale), half);
        const float3 end = float3_sub(float3_scale(limb->to, scale), half);
        const float3 local = limb->parent < 0 ? pivots[place] : float3_sub(pivots[place], pivots[above]);
        const float thick = (limb->radius.x + limb->radius.y) * scale;
        const float3 along = float3_scale(float3_abs(float3_sub(end, pivots[place])), 0.5f);
        const float3 size = float3_single(thick * 0.5f);
        const entity bone = spawn_body_bone(world, prefab_bone, skeleton, limb->parent < 0 ? skeleton : links.value[above],
            pivots[place], local, limb->hangs ? float3_max(size, along) : size);
        zox_setv(bone, BoneCentre, float3_mid(pivots[place], end));
        zox_add(bone, JointBall);
        zox_setv(bone, JointAxis, float3_normalize(float3_sub(end, pivots[place])));
        zox_setv(bone, JointLimits, limb_twist);
        zox_setv(bone, JointCone, limb->hangs ? strand_cone : limb_cone);
        if (!limb->hangs && !limb->bell) {
            zox_add(bone, BoneSway);
        } else if (limb->hangs && !limb->place) {
            zox_add(bone, TentacleBone);
        }
        if (limb->bell) {
            zox_add(bone, BellBone);
            zox_setv(bone, Scale3, float3_one);
            zox_setv(bone, LocalScale3, float3_one);
        } else if (limb->parent >= 0 && limbs->value[limb->parent].bell) {
            zox_add(bone, DisableParentScale);      // its place goes with the bell, its size is its own
        }
        add_to_BoneLinks(&links, bone);
    }
    const entity core = zox_get_link(world, owner, CoreLink);
    if (zox_valid(core) && links.length) {
        spawn_renderer_child(world, prefab_renderer_child, links.value[0], get_model_lod_mesh(world, core, zox_getv(core, NodeDepth)));
    }
    // a character of a bell: its box is that, set here as its model was made before it
    if (zox_has(owner, VoxOwner) && zox_has(model, FleshSize)) {
        grow_bounds3(world, owner, zox_getm(owner, Bounds3D), calculate_vox_bounds(zox_getv(model, FleshSize), scale));
    }
    zox_set_ptr(skeleton, BoneLinks, links);
    if (zox_has(owner, SimulationNear)) {
        bone_bodies_make(world, owner, skeleton, &links);
    }
    dispose_BoneLinks(&links);
    zox_add(skeleton, SkeletonDirty);
}

void limb_bones_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity model = zox_get_link(world, e, VoxLink);
        if (!zox_valid(model) || zox_has(model, Generating) || !zox_has(model, ModelLimbs)) {
            continue;
        }
        limb_bones_spawn(world, e, model);
        zox_remove(e, GenerateLimbBones);
    }
    zox_sys_on_end();
} zoxd_system(limb_bones_system);

static void zox_systems_limbs(ecs* world) {
    zox_system_1(
        limb_bones_system,
        zoxp_spawn,
        [none] models.GenerateLimbBones,
    );
}
