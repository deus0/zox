entity spawn_cube_with_shader(
    ecs* world,
    entity prefab,
    float3 position,
    float scale1,
    entity shader)
{
    if (!zox_valid(shader)) {
        zox_loge("spawn_cube failed [shader] invalid");
        return 0;
    }
    zox_instance(prefab);
    zox_name("cube");
    zox_setv(e, Position3D, position);
    zox_setv(e, Scale1, scale1);
    zox_add(e, MeshBasic3);
    const guint material = link_gpu_material(world, e, shader);
    if (material) {
        const MaterialBasic3D attributes = create_MaterialBasic3D(material);
        zox_set_data(e, MaterialBasic3D, attributes);
    } else {
        zox_add(e, MaterialBasic3D);    // the restore looks its uniforms up
    }
    return e;
}

entity spawn_cube(
    ecs* world,
    entity prefab,
    float3 position,
    float scale1)
{
    return spawn_cube_with_shader(
        world,
        prefab,
        position,
        scale1,
        shader_basic3);
}
