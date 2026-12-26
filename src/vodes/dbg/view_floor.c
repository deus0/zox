// a brick floor built over the player to picture blocks on, in the light there (smash_view.c, block_shot.c)
#define view_floor_high 14          // blocks over the player

// its blocks queued and its middle, 0 till the chunks there are loaded
static byte view_floor_build(ecs* world, entity character, entity terrain, int3* floor) {
    const entity bricks = zox_get_child_by_id(world, zox_get_parent(world, terrain), zox_id(BlockBricks));
    const float3 p = float3_scale(zox_getv(character, Position3D), 1 / zox_getv(terrain, BlockScale));
    *floor = (int3) { (int) floorf(p.x), (int) floorf(p.y) + view_floor_high, (int) floorf(p.z) };
    byte3 local;
    for (int x = -6; x <= 6; x += 6) for (int z = -5; z <= 5; z += 5) {
        const entity chunk = terrain_chunk_local(world, terrain, int3_add(*floor, (int3) { x, 0, z }), &local);
        if (!zox_valid(chunk) || zox_has(chunk, Generating)) {
            return 0;
        }
    }
    for (int x = -6; x <= 6; x++) for (int z = -5; z <= 5; z++) {
        const entity chunk = terrain_chunk_local(world, terrain, int3_add(*floor, (int3) { x, 0, z }), &local);
        a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = zox_getv(bricks, BlockIndex), .position = local });
    }
    return 1;
}

// the player's camera let go of and put off blocks from what stands on the floor's middle, looking at it
static void view_floor_camera(ecs* world, entity player, entity terrain, int3 floor, float3 off) {
    const entity camera = zox_get_link(world, player, CameraLink);
    if (zox_get_parent(world, camera)) {
        zox_set_parent(world, camera, 0);
    }
    const float scale = zox_getv(terrain, BlockScale);
    const float3 middle = { (floor.x + 0.5f) * scale, (floor.y + 1.25f) * scale, (floor.z + 0.5f) * scale };
    const float3 eye = float3_add(middle, float3_scale(off, scale));
    zox_setv(camera, Position3D, eye);
    zox_setv(camera, Rotation3D, camera_look_at(eye, middle));
}
