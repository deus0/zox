// tst: map2, a 2D land's map (chunks2) is its tiles, each its block's colour, black past it, a place as far off as it is
//  - run: bash bsh/tst.sh map2 --module maps
static byte zox_tst_map2_tile(lint seed, int2 tile) {
    (void) seed;
    return tile.x < 4 ? 1 : tile.y < 4 ? 2 : 1;
}

static void zox_tst_map2_check(ecs* world) {
    const entity realm = zox_new(), terrain = spawn_chunk2_parent(world, realm);
    const color low = { 200, 10, 10, 255 }, high = { 10, 10, 200, 255 };
    spawn_block2(world, realm, 1, 1, "low", low, 0);
    spawn_block2(world, realm, 2, 1, "high", high, 0);
    zox_setv(terrain, Scale1, 0.5f);
    spawn_chunks2(world, terrain, int2_zero, int2_zero, 1, zox_tst_map2_tile);
    zox_tst_check(map_land(world, realm) == terrain && map_has_land(world, terrain), "it has no land to map");
    zox_tst_check(map_block_scale(world, terrain) == 0.5f && map_chunk_length(world, terrain) == chunk2_length, "its blocks aren't its tiles");
    const byte flip_x = zox_maps_flip_x, flip_z = zox_maps_flip_z;
    zox_maps_flip_x = zox_maps_flip_z = 0;
    TextureData data = { 0 };
    const int2 texels = { 16, 16 };
    resize_TextureData(&data, texels.x * texels.y);
    draw_map_view(world, terrain, (int2) { 4, 4 }, texels, 1, &data, NULL, int2_zero);      // its lower left is -4 -4
    zox_tst_check(color_equal(data.value[0], color_black), "past its land isn't black");
    zox_tst_check(color_equal(data.value[7 + 7 * 16], low), "left of its middle is the wrong tile");
    zox_tst_check(color_equal(data.value[8 + 7 * 16], high), "under its middle is the wrong tile");
    zox_tst_check(color_equal(data.value[8 + 8 * 16], low), "its middle is the wrong tile");
    zox_maps_flip_x = flip_x;
    zox_maps_flip_z = flip_z;
    free(data.value);
    const entity e = zox_new();
    zox_setv(e, Position2, ((float2) { 3, 5 }));
    const float3 at = map_position(world, e);
    zox_tst_check(at.x == 3 && at.z == 5, "one at 3 5 is at [%f %f]", at.x, at.z);
    zox_setv(e, Rotation2, -90 * degrees_to_radians);       // up
    zox_tst_check(float_abs(map_facing(world, e)) < 0.01f, "one going up is turned [%f]", map_facing(world, e));
    zox_setv(e, Rotation2, 0);      // right
    zox_tst_check(float_abs(map_facing(world, e) + 90 * degrees_to_radians) < 0.01f, "one going right is turned [%f]", map_facing(world, e));
    zox_delete(e);
    zox_delete(realm);
}
