// tst: backdrop2, a backdrop's chunks are made round who its terrain's are, and go with them (spawn_backdrop2, sys/stream.c)
//  - run: bash bsh/tst.sh backdrop2
static byte zox_tst_backdrop_at(lint seed, int2 tile) {
    (void) seed;
    return tile.y < 0;
}

static void zox_tst_backdrop_check(ecs* world) {
    const entity realm = zox_new();
    zox_setv(realm, Seed, 1);
    const int2 rows = { -1, 0 }, back_rows = { 0, 0 };
    const entity terrain = spawn_chunk2_parent(world, realm);
    set_terrain2_streamed(world, terrain, rows, zox_tst_backdrop_at);
    const entity backdrop = spawn_backdrop2(world, terrain, back_rows, zox_tst_backdrop_at);
    zox_setv(terrain, Scale1, 1);
    zox_setv(backdrop, Scale1, 1);
    const entity e = zox_new();
    zox_setv(e, Position2, ((float2) { 1, 1 }));
    set_streamer2(world, e, terrain, 1);
    const int columns[] = { 0, 10 };
    for (int c = 0; c < 2; c++) {
        zox_setv(e, Position2, ((float2) { columns[c] * chunk2_length + 1, 1 }));
        for (int i = 0; i < 8; i++) {
            zox_run(world, zox_id(chunk2_stream_system));
        }
        zox_tst_check(find_chunk2(world, terrain, (int2) { columns[c] + 1, -1 }) && find_chunk2(world, backdrop, (int2) { columns[c] - 1, 0 }) &&
            find_chunk2(world, backdrop, (int2) { columns[c] + 1, 0 }), "at column [%i] a chunk's missing", columns[c]);
        entity_array_d* chunks = zox_children_collect(world, backdrop, zox_id(Chunk2));
        zox_tst_check(chunks->size == 3, "at column [%i] the backdrop has [%i] chunks, not 3", columns[c], (int) chunks->size);
        dispose_entity_array_d(chunks);
    }
    zox_tst_check(zox_get_child_by_id(world, realm, zox_id(Chunk2Parent)) == terrain, "the realm's terrain is its backdrop");
    zox_delete(terrain);
    zox_tst_check(!zox_alive(backdrop), "its terrain gone, a backdrop stayed");
    zox_delete(e);
    zox_delete(realm);
}
