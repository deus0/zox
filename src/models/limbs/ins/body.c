// a grown model (ModelLimbs) drawn on its skeleton: its limbs bones (sys/bones.c) that bend in the wind (bones/sys/sway.c)
//  - owner: where its cube's middle is (Position3D, Rotation3D), RenderDepth and light. Its skeleton once the model's done
void limbs_body_begin(ecs* world, entity owner, entity model) {
    if (!zox_has(owner, Rotation3D)) {      // its bones only follow one with it (transform3_children_system)
        zox_setv(owner, Rotation3D, quaternion_identity);
    }
    zox_link(world, owner, VoxLink, model);
    zox_add(owner, SkeletonOwner);
    zox_add(owner, GenerateLimbBones);
}

void limbs_body_end(ecs* world, entity owner) {
    if (zox_has(owner, GenerateLimbBones)) {     // its model was still growing, no skeleton yet
        zox_remove(owner, GenerateLimbBones);
    } else {
        zox_delete(zox_get_link(world, owner, SkeletonLink));
        zox_unlink_all(world, owner, SkeletonLink);
    }
    zox_unlink_all(world, owner, VoxLink);
    zox_remove(owner, SkeletonOwner);
}

// one by itself
entity spawn_limbs_body(ecs* world, entity model, float3 position, float4 rotation) {
    const entity e = zox_new();
    zox_set_unique_name(e, "limbs_body");
    zox_setv(e, Position3D, position);
    zox_setv(e, Rotation3D, rotation);
    zox_setv(e, RenderDepth, zox_getv(model, NodeDepth));
    limbs_body_begin(world, e, model);
    return e;
}
