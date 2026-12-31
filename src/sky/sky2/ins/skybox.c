static entity shader_skybox2;

entity spawn_skybox2(ecs* world, entity owner, byte daylight) {
    zox_instance(prefab_skybox2);
    zox_set_parent(world, e, owner);
    if (daylight) {
        zox_add(e, SkyDaylight);
    }
    if (shader_skybox2) {
        zox_link(world, e, ShaderLink, shader_skybox2);
        zox_add(e, MaterialRequest);
    }
    return e;
}
