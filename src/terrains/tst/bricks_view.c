// the fixture of tst mesh_fade and terrain_render: a block of bricks in an air chunk in the void (air_chunk.c), the menu's camera
//  in front of it looking at it, the ui hidden
void zox_tst_bricks_view_setup() {
    terrain_lod_far = 1;
    world_height_default = 1;
}

// once the air chunk is there: the bricks and the camera, its chunk, 0 until then
static entity zox_tst_bricks_view_make(ecs* world) {
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    // a block of bricks in the air, the camera in front of it, the void its background
    const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
    for (byte x = 5; x <= 10; x++) for (byte y = 4; y <= 9; y++) for (byte z = 5; z <= 10; z++) {
        zox_tst_room_set(world, chunk, (byte3) { x, y, z }, bricks, 0);
    }
    const entity camera = main_cameras[0];
    const float3 eye = zox_tst_air_position(world, chunk, (float3) { 7.5f, 7, 15 });
    zox_tst_lids_make_void(world, camera);
    zox_setv(camera, Color, ((color) { 0, 0, 0, 255 }));
    zox_setv(camera, Position3D, eye);
    zox_setv(camera, Rotation3D, camera_look_at(eye, zox_tst_air_position(world, chunk, (float3) { 7.5f, 6.5f, 7.5f })));
    nohud = 1;
    return chunk;
}
