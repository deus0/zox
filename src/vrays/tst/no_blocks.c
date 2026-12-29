// tst: raycast_no_blocks, a ray on land without chunks (a smooth terrain) hits none and what it had hit is cleared
//  - a realm and a terrain with nothing on them: a character on one casts its ray each frame, it crashed
//  - run: bash bsh/tst.sh raycast_no_blocks
static void zox_tst_ray_no_blocks_check(ecs* world) {
    const entity realm = zox_new(), terrain = zox_new();
    zox_add(realm, BlockLinks);
    zox_set_parent(world, terrain, realm);
    RaycastVoxelData data = { .result = rayhit_terrain, .chunk = terrain };
    const byte hit = raycast_terrain(world, 0, terrain, (float3) { 0, 1, 0 }, (float3) { 0, -1, 0 }, 8, &data);
    zox_tst_check(hit == rayhit_none, "a ray on land without blocks hit [%i]", hit);
    zox_tst_check(!data.result && !data.chunk, "it kept what it hit before, [%i] in a chunk", data.result);
    zox_delete(realm);
}
