// a material's texture, 0 if it's not to be drawn yet: a tilemap waits till its pixels are up (TextureDirty). A liquid's is animated,
//  dirty again at each of its frames, and its last one's still there: skipped then, the water would flicker
static guint material2_texture(ecs* world, entity material, byte transparent) {
    const entity texture = zox_get_link(world, material, MeshTextureLink);
    return texture && (transparent || !zox_has(texture, TextureDirty)) ? zox_getv(texture, TextureGPULink) : 0;
}

// a terrain's tiles by its materials: each has its program, its texture, how far off it's drawn and the haze over it
static void render_tile_meshes2(iter* it, byte transparent) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_up(Chunk2Position);
    zox_sys_in_up(Scale1);
    zox_sys_in(MeshGPULink);
    zox_sys_in(UvsGPULink);
    zox_sys_in(MeshRenderCount);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(UvsGPULink, uvs);
        zox_sys_i(MeshRenderCount, count);
        if (!count->value || !mesh->value.x || !mesh->value.y || !uvs->value) {
            continue;
        }
        const entity material = zox_get_link(world, e, MaterialLink);
        const guint program = material ? zox_getv(material, MaterialGPULink) : 0;
        const guint texture_id = material ? material2_texture(world, material, transparent) : 0;
        if (!program || !texture_id) {
            continue;
        }
        const int2 tile = chunk2_local_to_world(up_Chunk2Position->value, int2_zero);
        const float scale = up_Scale1->value;
        const MaterialTextured2D attributes = create_MaterialTextured2D(program);
        zox_gpu_material(program);
        zox_gpu_float4x4(attributes.camera_matrix, render_camera_matrix);
        zox_gpu_float3(attributes.position, (float3) { tile.x * scale, tile.y * scale, zox_getv(material, PictureDepth) });
        zox_gpu_float(attributes.scale, scale);
        zox_gpu_float(zox_gpu_get_material_property(program, "tile_span"), block2_span);
        if (transparent) {
            zox_gpu_float(zox_gpu_get_material_property(program, "time"), (float) fmod(zox_current_time, 2 * M_PI));
        } else {
            const int2 tiles = zox_getv(zox_get_link(world, material, MeshTextureLink), TilemapSize);
            zox_gpu_float2(zox_gpu_get_material_property(program, "tile_size"), (float2) { 1.0f / tiles.x, 1.0f / tiles.y });
            zox_gpu_float4(zox_gpu_get_material_property(program, "haze"), color_to_float4(zox_getv(material, Haze)));
        }
        zox_gpu_bind_texture(texture_id);
        zox_gpu_bind_buffer_element(mesh->value.x);
        zox_gpu_bind_buffer_array(mesh->value.y);
        zox_gpu_enable_attribute_float2(attributes.vertex_position);
        zox_gpu_bind_buffer_array(uvs->value);
        zox_gpu_enable_attribute_float2(attributes.vertex_uv);
        zox_gpu_render(count->value);
        zox_gpu_disable_attribute(attributes.vertex_uv);
        zox_gpu_disable_attribute(attributes.vertex_position);
        zox_gpu_reset_mesh();
        zox_gpu_reset_texture();
        zox_disable_material();
    }
}

void tile_mesh2_render_system(iter* it) {
    zox_sys_on_begin();
    render_tile_meshes2(it, 0);
    zox_sys_on_end();
} zoxd_system(tile_mesh2_render_system);

// liquids, blended over the world and who's in it: after all that's drawn whole
void liquid_mesh2_render_system(iter* it) {
    zox_sys_on_begin();
    zox_gpu_enable_blend();
    render_tile_meshes2(it, 1);
    zox_gpu_disable_blend();
    zox_sys_on_end();
} zoxd_system(liquid_mesh2_render_system);
