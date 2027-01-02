// models lit as in a studio (zox_studio_light), by their box of voxels (LightVolumeGPULink): instances, which share vox_instance's matrices,
//  and bodies, each of their bones turning the light the other way
entity material_vox_studio = 0;
entity material_bone_studio = 0;

typedef struct {
    gint vertex_position;
    gint vertex_color;
    guint camera_matrix;
    gint outline;
    gint volume;
    gint volume_place;
    gint shadows;
    gint model_matrix;      // a body's, its mesh's to the world
    gint is_smooth;         // its mesh runs between its voxels (SmoothMesh)
} MaterialVoxStudio;
zoxc_custom(MaterialVoxStudio);

MaterialVoxStudio create_MaterialVoxStudio(const uint material) {
    return (MaterialVoxStudio) {
        zox_gpu_get_material_attribute(material, "vertex_position"),
        zox_gpu_get_material_attribute(material, "vertex_color"),
        zox_gpu_get_material_property(material, "camera_matrix"),
        zox_gpu_get_material_property(material, "outline"),
        zox_gpu_get_material_property(material, "volume"),
        zox_gpu_get_material_property(material, "volume_place"),
        zox_gpu_get_material_property(material, "shadows"),
        zox_gpu_get_material_property(material, "model_matrix"),
        zox_gpu_get_material_property(material, "is_smooth")
    };
}

// the model drawn next is lit by this box
static inline void studio_light_bind(const MaterialVoxStudio* studio, guint volume, float4 place) {
    zox_gpu_float4(studio->volume_place, place);
    zox_gpu_bind_texture3(volume);
}

static void material_vox_studio_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const MaterialVoxStudio data = create_MaterialVoxStudio(zox_getv(e, MaterialGPULink));
        zox_set_data(e, MaterialVoxStudio, data);
    }
}
