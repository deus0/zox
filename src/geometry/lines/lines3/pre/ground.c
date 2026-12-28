entity prefab_ground_grid;

entity spawn_prefab_ground_grid(ecs* world) {
    zox_prefab();
    zox_prefab_name("ground_grid");
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, GroundGrid, ((ground_grid) { color_white, color_red, color_blue }));
    const entity material = spawn_material_request(world, "material_ground_grid", "ground_grid.vert", "ground_grid.frag");
    if (material) {
        zox_add(material, MaterialGroundGrid);
        zox_link(world, e, MaterialLink, material);
    }
    return e;
}

// Grid lines on the ground (y 0, or as high as it's put) for one camera: a metre apart, a bolder one each ten, fading with
//  distance, the lines through the world's middle in colors of their own. Any other camera doesn't draw it (CameraRenderer);
//  the camera's child, gone with it
entity spawn_ground_grid(ecs* world, entity camera, ground_grid colors) {
    zox_instance(prefab_ground_grid);
    zox_setv(e, GroundGrid, colors);
    zox_add(e, DisableParentTransform);
    zox_set_parent(world, e, camera);
    zox_set_link(world, e, CameraRenderer, camera);
    return e;
}
