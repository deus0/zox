// their shaders asked for the first time it's on; meshes made before keep the light in their colours till they're made again
void studio_light_set(ecs* world, byte on) {
    zox_studio_light = on;
    if (!on || material_vox_studio || !material_vox_instance) {
        return;
    }
    material_vox_studio = spawn_material_request(world, "material_vox_studio", "vox_studio.vert", "vox_studio.frag");
    if (material_vox_studio) {
        zox_add(material_vox_studio, MaterialVoxStudio);
    }
    material_bone_studio = spawn_material_request(world, "material_bone_studio", "bone_studio.vert", "vox_studio.frag");
    if (material_bone_studio) {
        zox_add(material_bone_studio, MaterialVoxStudio);
        zox_add(material_bone_studio, MaterialBone);
    }
}
