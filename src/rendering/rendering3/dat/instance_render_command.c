typedef struct {
    entity mesh;
    byte sway;      // uses sway material, transforms are model matrices not mvp
    entity see_through; // its model's see through mesh at the same lod (TransparentMesh), drawn after, blended; 0 none
    float alpha;    // under 1 its instances are faint (their Alpha: a ghost hand), drawn after, blended
    float radius;   // its mesh's, its instances culled by it
    entity model;   // whose light box it is, asked for while an instance is in view; 0 drawn as ever
    guint volume;   // its model's light box, drawn lit by it (vox_studio.c); 0 none
    float4 volume_place;
    float4x4_array_d* transforms;
} InstanceRenderCommand;
zoxel_dynamic_array(InstanceRenderCommand)

byte has_mesh(InstanceRenderCommand_array_d* commands, entity mesh, int *index) {
    for (size_t i = 0; i < commands->size; i++) {
        if (commands->data[i].mesh == mesh) {
            *index = i;
            return 1;
        }
    }
    return 0;
}
