// unique mesh, need to instance these! drawn with a shader (shader_textured3D, shader_textured3_overlay)
entity spawn_cube_textured_with_shader(
    ecs* world,
    entity prefab,
    entity texture,
    float3 position,
    float scale,
    entity shader_entity)
{
    zox_instance(prefab);
    zox_name("cube_textured");
    zox_add(e, TexturedMesh3);
    zox_setv(e, Position3D, position);
    zox_setv(e, Scale1, scale);
    if (zox_valid(texture)) {
        clone_texture_data(world, e, texture);
    }
    if (!zox_valid(shader_entity)) {
        return e;
    }
    const guint material = link_gpu_material(world, e, shader_entity);
    if (material) {
        const MaterialTextured3D attributes = create_MaterialTextured3D(material);
        zox_set_data(e, MaterialTextured3D, attributes);
    } else {
        zox_add(e, MaterialTextured3D);     // the restore looks its uniforms up
    }
    return e;
}

entity spawn_cube_textured(
    ecs* world,
    entity prefab,
    entity texture,
    float3 position,
    float scale)
{
    return spawn_cube_textured_with_shader(world, prefab, texture, position, scale, shader_textured3D);
}
