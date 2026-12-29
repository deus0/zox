// what the tools that picture models share (realm_blocks.c, model_sheet.c): a model copied with meshes of its own, shown to one camera

#define realm_blocks_view_depth 5

// a camera drawing only what's linked to it (CameraRenderer), in a part of the window
entity spawn_view_camera(ecs* world, float4 cell) {
    const entity camera = spawn_viewport_camera(world, main_app, dbg_view_spot, quaternion_identity, dbg_view_fov, cell);
    zox_add(camera, CameraFilter);
    zox_setv(camera, Color, ((color) { 96, 96, 96, 255 }));
    return camera;
}

byte view_tools_ready(ecs* world) {
    return zox_valid(main_app) && zox_has(main_app, ShadersReady) && zox_valid(local_game) && zox_valid(main_cameras[0]) &&
        zox_valid(zox_get_link(world, zox_players[0], MenuStart));
}

// the main menu and its view hidden
void view_hide_menu(ecs* world) {
    zox_delete(zox_get_link(world, zox_players[0], MenuStart));
    const entity menu = zox_get_link(world, main_cameras[0], RenderTextureLink);
    if (zox_valid(menu)) {
        zox_add(menu, Invisible);
    }
}

// a model's finest mesh (as one up close shows), once generated and built, else 0
entity view_model_mesh(ecs* world, entity model) {
    if (!zox_valid(model) || zox_has(model, Generating)) {
        return 0;
    }
    const entity mesh = get_lodded_model(world, model, zox_getv(model, NodeDepth));
    const entity see_through = zox_valid(mesh) ? mesh_see_through_of(world, mesh) : 0;     // a potion's glass
    return zox_valid(mesh) && !zox_has(mesh, BuildMesh) && mesh_index_count(world, mesh) &&
        (!see_through || !zox_has(see_through, BuildMesh)) ? mesh : 0;
}

// source's see through voxels (a potion's glass) too on copy
void view_model_materials(ecs* world, entity copy, entity source) {
    if (zox_has(source, MaterialIDs)) {
        const MaterialIDs* ids = zox_get(source, MaterialIDs);
        const entity solid = get_lodded_model(world, source, zox_getv(source, NodeDepth));
        const entity material = zox_get_link(world, mesh_see_through_of(world, solid), MaterialLink);
        set_new_vox_lods_materials(world, copy, zox_getv(source, NodeDepth), ids->value, ids->length, material, NULL);
    }
}

// a realm's models have voxels but no meshes (the terrain bakes them): source copied into a model of lods
entity spawn_view_model_copy(ecs* world, entity source, const char* name) {
    const entity copy = spawn_vox_lods(world, 0, name, zox_getv(source, NodeDepth), NULL);
    zox_setv(copy, CloneVox, 1);
    zox_set_link(world, copy, CloneVoxLink, source);
    view_model_materials(world, copy, source);
    return copy;
}

// a copy of mesh at a place, drawn on camera alone
entity spawn_view_clone(ecs* world, entity mesh, entity camera, float3 position) {
    const entity clone = spawn_mesh3_clone(world, mesh);
    zox_add(clone, VoxMesh);
    zox_set_unique_name(clone, "view_model");
    zox_setv(clone, Position3D, position);
    zox_setv(clone, Rotation3D, quaternion_identity);
    zox_setv(clone, Scale1, 1);
    zox_link(world, clone, CameraRenderer, camera);
    const entity glass = spawn_mesh3_clone_see_through(world, mesh, clone);
    if (glass) {
        zox_link(world, glass, CameraRenderer, camera);
    }
    return clone;
}

// camera looking at the spot from direction, far enough a sphere there fits
float view_camera_fit(ecs* world, entity camera, float3 direction, float radius) {
    const float distance = radius / sinf(dbg_view_fov * 0.5f * degreesToRadians) * 1.1f;
    const float3 position = float3_add(dbg_view_spot, float3_scale(direction, distance));
    zox_setv(camera, Position3D, position);
    zox_setv(camera, Rotation3D, camera_look_at(position, dbg_view_spot));
    zox_setv(camera, CameraNearDistance, distance - radius * 1.2f);
    zox_setv(camera, CameraFarDistance, distance + radius * 1.2f);
    return distance;
}
