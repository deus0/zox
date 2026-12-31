// tst: tile_water, a 2D body is InWater while its middle's in a liquid's tile (sys/inside.c, eve/water.c)
//  - in, out, over a chunk's side in the water still in it, off the land out of it; rock and an open block aren't water
//  - dropped in fast it splashes, lowered in it doesn't
//  - run: bash bsh/tst.sh tile_water
enum { zox_tst_pool_rock = 1, zox_tst_pool_water, zox_tst_pool_grass };

// water under y 0 left of x 8, the rest rock; grass one can go into over it at x 12
static byte zox_tst_pool_at(lint seed, int2 tile) {
    (void) seed;
    return tile.y >= 0 ? (tile.x == 12 && !tile.y ? zox_tst_pool_grass : 0) : tile.x < 8 ? zox_tst_pool_water : zox_tst_pool_rock;
}

static byte zox_tst_pool_goes(ecs* world, entity e, int2 tile) {
    zox_setv(e, Position2, ((float2) { (tile.x + 0.5f) * zox_tst_tile_scale, (tile.y + 0.5f) * zox_tst_tile_scale }));
    zox_run(world, zox_id(chunk2_link_system));
    zox_run(world, zox_id(unlink_system));
    zox_run(world, zox_id(inside_block2_system));
    return zox_has(e, InWater);
}

static int zox_tst_pool_drops(ecs* world) {
    return zox_count_types(Velocity2D);       // bodies and drops, all that moves
}

static void zox_tst_pool_check(ecs* world) {
    const entity realm = zox_new();
    spawn_block2(world, realm, zox_tst_pool_rock, 1, "rock", color_white, 0);
    const entity water = spawn_block2_liquid(world, realm, zox_tst_pool_water, 2, "water", 0);
    const entity grass = spawn_block2(world, realm, zox_tst_pool_grass, 3, "grass", color_white, 0);
    zox_setv(grass, BlockCollider, zox_block_air);
    zox_tst_check(zox_getv(water, BlockCollider) == zox_block_air, "one can't go into water");
    const entity terrain = spawn_chunk2_parent(world, realm);
    zox_setv(terrain, Scale1, zox_tst_tile_scale);
    spawn_chunks2(world, terrain, int2_single(-1), int2_zero, 0, zox_tst_pool_at);
    const entity e = zox_new();
    zox_setv(e, Velocity2D, float2_zero);
    set_tile_body(world, e, terrain, (float2) { 1, 1 }, float2_single(0.5f));
    zox_tst_check(!zox_tst_pool_goes(world, e, (int2) { 2, 3 }), "in the air it's in water");
    const int before = zox_tst_pool_drops(world);
    zox_tst_check(zox_tst_pool_goes(world, e, (int2) { 2, -2 }), "in the pool it's not in water");
    zox_tst_check(zox_tst_pool_drops(world) == before, "lowered in it splashed");
    zox_tst_pool_goes(world, e, (int2) { -2, -2 });
    zox_tst_check(zox_tst_pool_goes(world, e, (int2) { -2, -2 }), "in the next chunk's water it's not in it");
    zox_tst_check(!zox_tst_pool_goes(world, e, (int2) { -2, 2 }) && !zox_has(e, InsideBlockDirty), "out of the pool it's still in water");
    zox_setv(e, Velocity2D, ((float2) { 0, -8 }));
    zox_tst_check(zox_tst_pool_goes(world, e, (int2) { -2, -1 }), "dropped in it's not in water");
    zox_tst_check(zox_tst_pool_drops(world) == before + splash2_drops, "dropped in it threw up [%i] drops", zox_tst_pool_drops(world) - before);
    zox_tst_pool_goes(world, e, (int2) { 12, 0 });
    zox_tst_check(!zox_tst_pool_goes(world, e, (int2) { 12, 0 }), "in grass it's in water");
    zox_tst_check(!zox_tst_pool_goes(world, e, (int2) { 12, -2 }), "in rock it's in water");
    zox_tst_check(zox_tst_pool_goes(world, e, (int2) { 2, -2 }), "back in the pool it's not in water");
    zox_tst_check(!zox_tst_pool_goes(world, e, (int2) { 200, -2 }), "off the land it's in water");
    zox_delete(e);
    zox_delete(realm);
}
