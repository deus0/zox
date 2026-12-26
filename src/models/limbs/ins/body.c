// a grown model (ModelLimbs) standing in the world by itself, its limbs bones (sys/bones.c) that bend in the wind
//  (bones/sys/sway.c); position its cube's middle
entity spawn_limbs_body(ecs* world, entity model, float3 position, float4 rotation) {
    const entity e = zox_new();
    zox_set_unique_name(e, "limbs_body");
    zox_setv(e, Position3D, position);
    zox_setv(e, Rotation3D, rotation);
    zox_setv(e, RenderDepth, zox_getv(model, NodeDepth));
    zox_link(world, e, VoxLink, model);
    zox_add(e, SkeletonOwner);
    zox_add(e, GenerateLimbBones);
    return e;
}
