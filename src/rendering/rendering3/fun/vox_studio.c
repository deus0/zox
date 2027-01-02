// the one that draws what this material does, lit as in a studio: 0 with the light off or its shader not there yet
static inline entity studio_material(ecs* world, entity material) {
    const entity studio = zox_studio_light && zox_valid(material) ? zox_get_link(world, material, MaterialStudioLink) : 0;
    return zox_valid(studio) && zox_getv(studio, MaterialGPULink) ? studio : 0;
}

static entity spawn_material_studio(ecs* world, entity material, const char* name, const char* vertex) {
    const entity e = spawn_material_request(world, name, vertex, "vox_studio.frag");
    if (e) {
        zox_add(e, MaterialVoxStudio);
        zox_link(world, material, MaterialStudioLink, e);
    }
    return e;
}

// their shaders asked for the first time it's on; meshes made before keep the light in their colours till they're made again
void studio_light_set(ecs* world, byte on) {
    zox_studio_light = on;
    if (!on || !zox_valid(material_vox_instance) || zox_valid(zox_get_link(world, material_vox_instance, MaterialStudioLink))) {
        return;
    }
    spawn_material_studio(world, material_vox_instance, "material_vox_studio", "vox_studio.vert");
    const entity bones = spawn_material_studio(world, material_bone, "material_bone_studio", "bone_studio.vert");
    if (bones) {
        zox_add(bones, MaterialBone);
    }
}
