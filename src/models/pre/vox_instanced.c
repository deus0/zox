// TransformMatrix, Invisible, InstanceLink (as its RenderDepth is set, rendering/sys/instance_lod.c)
entity spawn_prefab_vox_instanced(ecs *world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("vox_instanced");
    zox_setv(e, RenderDepth, 0);
    zox_setv(e, BlockScale, vox_model_scale);
    zox_setv(e, Bounds3D, float3_single(0.25f));
    return e;
}
