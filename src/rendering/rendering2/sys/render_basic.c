// This renders Character2Ds and any other 2D assets
// This is called in Render3D due to transform needed
void render_material2_system(iter* it) {
    zox_sys_on_begin();
    if (!global_mesh2.x || !global_mesh2.y) {
        if (!global_mesh2.x) {
            zox_loge("global_mesh2.x 0")
        }
        if (!global_mesh2.y) {
            zox_loge("global_mesh2.y 0")
        }
        return;
    }

    zox_gpu_enable_blend();
    // zox_gpu_disable_depth_test();
    // zox_gpu_disable_culling();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position2);
    zox_sys_in(Rotation2);
    zox_sys_in(Scale1);
    zox_sys_in(FlipX);
    zox_sys_in(PictureFlip);
    zox_sys_in(Brightness);
    zox_sys_in(MaterialGPULink);     // its own, or none: the one they all can draw with
    zox_sys_in(TextureGPULink);     // its own, or none: its MeshTextureLink's, one many can share
    zox_sys_in(PictureScale);
    zox_sys_in(PictureDepth);
    const uint common = material_textured2D ? zox_getv(material_textured2D, MaterialGPULink) : 0;
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(Position2, position2);
        zox_sys_i(Rotation2, rotation2D);
        zox_sys_i(Scale1, scale1D);
        zox_sys_i(FlipX, flip);
        zox_sys_i(Brightness, brightness);
        zox_sys_e();
        const entity shared = TextureGPULink_ ? 0 : zox_get_link(world, e, MeshTextureLink);
        const uint texture = TextureGPULink_ ? TextureGPULink_[i].value : shared ? zox_getv(shared, TextureGPULink) : 0;

        if (!texture) {
            continue;
        }
        const uint material = MaterialGPULink_ ? MaterialGPULink_[i].value : common;
        if (!material) {
            zox_loge("invalid material2D");
            continue;
        }

        const float wide = PictureScale_ ? PictureScale_[i].value : 1, up = scale1D->value * (wide - 1) / 2;
        MaterialTextured2D attributes = create_MaterialTextured2D(material);

        zox_gpu_material(material);
        zox_gpu_bind_texture(texture);

        zox_gpu_bind_buffer_element(global_mesh2.x);
        zox_gpu_bind_buffer_array(global_mesh2.y);
        zox_gpu_enable_attribute_float2(attributes.vertex_position);
        zox_gpu_bind_buffer_array(global_mesh_uvs);
        zox_gpu_enable_attribute_float2(attributes.vertex_uv);

        zox_gpu_float4x4(attributes.camera_matrix, render_camera_matrix);
        zox_gpu_float3(attributes.position, (float3) { position2->value.x, position2->value.y + up, PictureDepth_ ? PictureDepth_[i].value : 0.1f });
        zox_gpu_float(attributes.angle, rotation2D->value);
        zox_gpu_float(attributes.scale, scale1D->value * wide);
        zox_gpu_float(attributes.flip, (PictureFlip_ ? PictureFlip_[i].value : flip->value));
        zox_gpu_float(attributes.brightness, brightness->value);
        zox_gpu_float(attributes.alpha, 1);

        zox_gpu_render(6);

        zox_gpu_bind_texture(0);
        zox_disable_material();
    }

    zox_gpu_disable_blend();
    // zox_gpu_enable_depth_test();
    // zox_gpu_enable_culling();
    zox_sys_on_end();
} zoxd_system(render_material2_system);
