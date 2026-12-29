// tst: tile_scenery, a chunk's scenery stands on its kinds' blocks with nothing over them, the same each time (sys/stand.c)
//  - bare: two chunks of hand-made ground, one over the other, a step in it, half its columns of a block nothing stands on
//  - its ground dug away it goes, put back it's there again; freed with its chunk
enum { scenery2_tst_grass = 1, scenery2_tst_rock };

// ground up to a height over the lower chunk's top row in some columns, so the chunk above says what's open
static byte scenery2_tst_at(lint seed, int2 tile) {
    (void) seed;
    const int top = tile.x < 8 ? chunk2_length - 1 : 12;
    return tile.y > top ? 0 : tile.x < 24 ? scenery2_tst_grass : scenery2_tst_rock;
}

// how many stand in chunk, their places summed; those not on grass with air over it counted wrong
static int scenery2_tst_count(ecs* world, entity terrain, entity chunk, float* sum, int* wrong) {
    int count = 0;
    *sum = 0;
    iter children = zox_children(world, chunk);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity e = children.entities[i];
            if (zox_has(e, Scenery2)) {
                const float2 at = zox_getv(e, Position2);
                const int2 tile = { (int) floorf(at.x), (int) floorf(at.y) - 1 };
                *wrong += chunk2_read_world_tile(world, terrain, tile) != scenery2_tst_grass || chunk2_read_world_tile(world, terrain, (int2) { tile.x, tile.y + 1 });
                *sum += at.x * 100 + at.y;
                count++;
            }
        }
    }
    return count;
}

static void scenery2_tst_check(ecs* world) {
    const entity realm = zox_new();
    zox_setv(realm, Seed, 3);
    spawn_scenery2_kind(world, realm, "tree", scenery2_tst_grass, 100, 0, 0);
    const entity terrain = spawn_chunk2_parent(world, realm);
    zox_setv(terrain, Scale1, 1);
    spawn_chunks2(world, terrain, int2_zero, (int2) { 0, 1 }, 0, scenery2_tst_at);
    const entity chunk = find_chunk2(world, terrain, int2_zero);
    zox_run(world, zox_id(scenery2_stand_system));
    float first, again;
    int wrong = 0;
    const int count = scenery2_tst_count(world, terrain, chunk, &first, &wrong);
    zox_tst_check(count >= 2 && count <= 24 / (scenery2_room + 1), "[%i] stand on 24 columns of grass", count);
    zox_tst_check(!wrong, "[%i] don't stand on grass in the open", wrong);
    // roofed over, a tile of the chunk above on each column
    const entity above = find_chunk2(world, terrain, (int2) { 0, 1 });
    int roofed = 0;
    for (int x = 0; x < 8; x++) {
        chunk2_write_tile(world, above, (int2) { x, 0 }, scenery2_tst_rock);
        roofed += scenery2_spot(3, x);
    }
    zox_run(world, zox_id(scenery2_stand_system));
    const int open = scenery2_tst_count(world, terrain, chunk, &again, &wrong);
    zox_tst_check(roofed && open == count - roofed, "[%i] of [%i] are left with [%i] roofed over", open, count, roofed);
    for (int x = 0; x < 8; x++) {
        chunk2_write_tile(world, above, (int2) { x, 0 }, 0);
    }
    zox_run(world, zox_id(scenery2_stand_system));
    zox_tst_check(scenery2_tst_count(world, terrain, chunk, &again, &wrong) == count && again == first, "in the open again they stand elsewhere");
    zox_delete(chunk);
    zox_tst_check(!zox_count_types(Scenery2), "[%i] are left without their chunk", (int) zox_count_types(Scenery2));
    zox_delete(realm);
}

static byte scenery2_tst_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tsts_tile_scenery(void) {
    zox_tst_add("tile_scenery", scenery2_tst_ready, scenery2_tst_check, 10);
    zox_tst_set_setup("tile_scenery", NULL, 1);
    zox_tst_set_manual("tile_scenery");
}
