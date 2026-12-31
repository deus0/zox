// tst: chunk2_links, a 2D body is on the list of the chunk it's in and no other
//  - it crosses to the next, goes off the land, comes back; its chunk made after it came; it or its chunk deleted
//  - find_bodies2_near finds who is near across a chunk's side, none further
static byte zox_tst_links2_ready(ecs* world) {
    zox_tst_waiting = "the 2D chunk prefab";
    return zox_valid(prefab_chunk2);
}

static int zox_tst_links2_listed(ecs* world, entity chunk, entity e) {
    const Chunk2Entities* entities = zox_get(chunk, Chunk2Entities);
    int count = 0;
    for (int i = 0; i < entities->length; i++) {
        count += entities->value[i] == e;
    }
    return count;
}

static void zox_tst_links2_go(ecs* world, entity e, float2 position) {
    zox_setv(e, Position2, position);
    zox_run(world, zox_id(chunk2_link_system));
    zox_run(world, zox_id(unlink_system));
}

static void zox_tst_links2_check(ecs* world) {
    const float side = chunk2_length * zox_tst_tile_scale;
    const entity realm = zox_new(), terrain = spawn_chunk2_parent(world, realm);
    zox_setv(terrain, Scale1, zox_tst_tile_scale);
    const entity west = spawn_chunk2(world, terrain, (int2) { -1, 0 }, NULL), middle = spawn_chunk2(world, terrain, int2_zero, NULL);
    const entity e = zox_new(), other = zox_new();
    set_tile_body(world, e, terrain, (float2) { 0.2f, 1 }, float2_single(0.5f));
    set_tile_body(world, other, terrain, (float2) { -0.2f, 1 }, float2_single(0.5f));
    zox_tst_links2_go(world, e, (float2) { 0.2f, 1 });
    zox_tst_links2_go(world, e, (float2) { 0.3f, 1 });
    zox_tst_check(zox_get_link(world, e, Chunk2Link) == middle && zox_tst_links2_listed(world, middle, e) == 1 &&
        !zox_tst_links2_listed(world, west, e) && zox_tst_links2_listed(world, west, other) == 1, "they aren't each in their own chunk once");
    entity found[4];
    zox_tst_check(find_bodies2_near(world, terrain, (float2) { 0.3f, 1 }, 1, found, 4) == 2, "the two aren't found across the chunks' side");
    zox_tst_check(find_bodies2_near(world, terrain, (float2) { 0.3f, 1 }, 0.1f, found, 4) == 1 && found[0] == e, "one further was found");
    zox_tst_check(find_bodies2_near(world, terrain, (float2) { 0.3f, 1 }, 1, found, 1) == 1, "more were found than there's room for");
    zox_tst_links2_go(world, e, (float2) { -1, 1 });
    zox_tst_check(zox_get_link(world, e, Chunk2Link) == west && zox_tst_links2_listed(world, west, e) == 1 &&
        !zox_tst_links2_listed(world, middle, e), "it didn't cross to the next chunk");
    zox_tst_links2_go(world, e, (float2) { side + 1, 1 });
    zox_tst_check(!zox_get_link(world, e, Chunk2Link) && !zox_tst_links2_listed(world, west, e), "off the land it's still in a chunk");
    const entity east = spawn_chunk2(world, terrain, (int2) { 1, 0 }, NULL);
    zox_tst_links2_go(world, e, (float2) { side + 1, 1 });
    zox_tst_check(zox_get_link(world, e, Chunk2Link) == east && zox_tst_links2_listed(world, east, e) == 1, "its chunk came and it isn't in it");
    zox_delete(east);
    zox_tst_links2_go(world, e, (float2) { 1, 1 });
    zox_tst_check(zox_get_link(world, e, Chunk2Link) == middle && zox_tst_links2_listed(world, middle, e) == 1, "its chunk deleted, it isn't in the next");
    zox_delete(e);
    zox_run(world, zox_id(unlink_system));
    zox_tst_check(!zox_get(middle, Chunk2Entities)->length, "deleted, it's still on its chunk's list");
    zox_delete(other);
    zox_delete(realm);
}
