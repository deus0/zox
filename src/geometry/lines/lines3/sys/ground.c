#define ground_grid_reach 400.0f    // metres from the camera it's drawn to
#define ground_grid_bold 10.0f      // metres between its bolder lines (ground_grid.frag's too)

// one quad under the camera, its lines drawn by the shader from where on it a pixel is
//  - measured from the bolder line nearest the camera, not the world's middle: far out a float's steps are wider than a line
void ground_grid_render_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const entity material_grid = zox_get_link(world, prefab_ground_grid, MaterialLink);
    const guint program = zox_valid(material_grid) ? zox_getv(material_grid, MaterialGPULink) : 0;
    if (!program || !global_mesh2.x || !global_mesh2.y) {
        zox_sys_on_end();
        return;
    }
    const MaterialGroundGrid* attributes = zox_get(material_grid, MaterialGroundGrid);
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(GroundGrid);
    camera_filtering_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(Position3D, position);
        zox_sys_i(GroundGrid, grid);
        camera_filtering_check();
        const float3 from = {
            roundf(render_camera_position.x / ground_grid_bold) * ground_grid_bold,
            position->value.y,
            roundf(render_camera_position.z / ground_grid_bold) * ground_grid_bold
        };
        const float4x4 model = float4x4_transform_scale3(from, quaternion_identity, float3_one);
        zox_gpu_material(program);
        zox_gpu_enable_blend();
        zox_gpu_disable_culling();      // from under it too
        zox_gpu_layered_begin();
        zox_gpu_set_depth_mask(0);      // what's behind it keeps its outline
        zox_gpu_float4x4(attributes->mvp_matrix, float4x4_multiply(model, render_camera_matrix));
        zox_gpu_float4(attributes->eye, (float4) { render_camera_position.x - from.x, render_camera_position.z - from.z, ground_grid_reach, 0 });
        zox_gpu_float4(attributes->zero, (float4) { -from.x, -from.z, 0, 0 });
        zox_gpu_float4(attributes->line_color, color_to_float4(grid->value.lines));
        zox_gpu_float4(attributes->x_color, color_to_float4(grid->value.x));
        zox_gpu_float4(attributes->z_color, color_to_float4(grid->value.z));
        zox_gpu_bind_buffer_element(global_mesh2.x);
        zox_gpu_bind_buffer_array(global_mesh2.y);
        zox_gpu_enable_attribute_float2(attributes->vertex_position);
        zox_gpu_render(6);
        zox_gpu_disable_attribute(attributes->vertex_position);
        zox_gpu_set_depth_mask(1);
        zox_gpu_layered_end();
        zox_gpu_enable_culling();
        zox_gpu_disable_blend();
        zox_gpu_reset_mesh();
        zox_disable_material();
    }
    zox_sys_on_end();
} zoxd_system(ground_grid_render_system);
