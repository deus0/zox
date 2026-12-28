// The model viewer: a model, or a mesh, on its own over a grid, seen by a camera that turns round it
//  - an instance of the mesh as it is, its buffers shared: no copy, and it changes as the mesh does
//  - only that camera draws it (CameraRenderer), and only it and the grid (CameraFilter): nothing of the world

// what's drawn of it, 0 nothing: a model's most detailed mesh, or itself with vertices and colours of its own
static entity model_view_mesh(ecs* world, entity e) {
    if (zox_has(e, Model) || zox_has(e, ModelGroup)) {
        return get_max_model_mesh(world, e);
    }
    return zox_has(e, MeshVertices) && zox_has(e, MeshIndicies) && zox_has(e, MeshGPULink) && zox_has(e, ColorsGPULink) ? e : 0;
}

static byte model_view_shows_model(ecs* world, entity e) {
    return (zox_has(e, Model) || zox_has(e, ModelGroup)) && zox_valid(model_view_mesh(world, e));
}

static byte model_view_shows_mesh(ecs* world, entity e) {
    return !zox_has(e, Model) && !zox_has(e, ModelGroup) && zox_valid(model_view_mesh(world, e)) && mesh_index_count(world, e) > 0;
}

entity spawn_window_model(ecs* world, entity canvas, entity source) {
    const int2 size = int2_half(zox_getv(canvas, LayoutSize));
    char name[64];
    get_editor_entity_label(world, source, name, sizeof(name));
    const entity3 e3 = spawn_viewer_window(world, canvas, name, float2_half, size, editor_icon_model);
    zox_add(e3.x, ModelUI);
    const entity2 view = spawn_viewer_picture(world, e3.z, size, float3_zero, (float3) { -0.4f, 0.6f, 0 });
    zox_add(view.y, CameraFilter);
    zox_setv(view.y, ViewOrbit, ((view_orbit) { float3_zero, 1, 1 }));
    spawn_ground_grid(world, view.y, (ground_grid) { editor_grid_line, editor_axis_x, editor_axis_z });
    const entity mesh = model_view_mesh(world, source);
    const entity e = zox_ins(world, prefab_renderer_instance);
    zox_set_unique_name(e, "model_view");
    zox_setv(e, BlockBrightness, 1);        // lit whatever the hour is
    zox_add(e, DisableParentTransform);
    zox_set_parent(world, e, view.y);
    zox_set_link(world, e, InstanceLink, mesh);
    zox_set_link(world, e, CameraRenderer, view.y);
    zox_add(e, ModelView);
    zox_add(mesh, MeshCloned);              // meshed now if it hasn't been
    return e3.x;
}
