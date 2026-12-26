// a grown model's skeleton: a bone a piece that has its own (CombineBones), on a ball joint along it
//  - how easily each bends (BoneSway) from how thin it is: a trunk hardly, twigs most
#define limb_sway 0.01f                 // radians a bone bends in the wind, a metre thick
static const float2 limb_twist = { -0.2f, 0.2f };
static const float limb_cone = 0.35f;   // the most it bends off the piece before it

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
        const entity bone = spawn_body_bone(world, prefab_bone, skeleton, limb->parent < 0 ? skeleton : links.value[above],
            pivots[place], local, float3_single(thick * 0.5f));
        zox_setv(bone, BoneCentre, float3_mid(pivots[place], end));
        zox_add(bone, JointBall);
        zox_setv(bone, JointAxis, float3_normalize(float3_sub(end, pivots[place])));
        zox_setv(bone, JointLimits, limb_twist);
        zox_setv(bone, JointCone, limb_cone);
        zox_setv(bone, BoneSway, limb_sway / thick);
        add_to_BoneLinks(&links, bone);
    }
    zox_set_ptr(skeleton, BoneLinks, links);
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
