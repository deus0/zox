// tst: perf_path_search, what a search costs (navi/fun/path.c): places it got to, us in all and for each 32 it goes on from (a frame's)
//  - bare: 8 by 8 chunks' heats made up, open ground flat and hilly with patches of road, to 90 blocks off; and into a place shut
//    off, searched for till it's given up
//  - run: bash bsh/tests/perf.sh perf_path_search --release
#define zox_tst_path_chunks 8

static byte zox_tst_path_hill(int x, int z, byte hills) {
    return hills ? 6 + (int) (sinf(x * 0.13f) * 3 + cosf(z * 0.17f) * 2) : 4;
}

static entity zox_tst_path_field(ecs* world, byte hills) {
    const byte depth = 4;
    const entity terrain = zox_new();
    zox_setv(terrain, BlockScale, 1);
    zox_setv(terrain, NodeDepth, depth);
    ChunkLinks links = { .value = create_int3_hashmap(zox_tst_path_chunks * zox_tst_path_chunks) };
    zox_set_ptr(terrain, ChunkLinks, links);
    const int last = zox_tst_path_chunks * 16 - 1;
    for (byte i = 0; i < zox_tst_path_chunks; i++) for (byte j = 0; j < zox_tst_path_chunks; j++) {
        const entity chunk = zox_new();
        zox_set(chunk, VoxelNodeQueue, { 0 });
        zox_set(chunk, NaviOctree, octree_leaf_init(navi_none));
        NaviOctree* heat = zox_getm(chunk, NaviOctree);
        for (byte x = 0; x < 16; x++) for (byte z = 0; z < 16; z++) {
            const int2 at = { i * 16 + x, j * 16 + z };
            const byte ground = zox_tst_path_hill(at.x, at.y, hills);
            const byte is_wall = (at.x == last - 1 && at.y >= last - 1) || (at.y == last - 1 && at.x >= last - 1);
            for (byte y = ground; !is_wall && y < ground + navi_drop; y++) {
                set_NaviOctree(heat, depth, (byte3) { x, y, z }, (at.x / 9 + at.y / 7) % 5 ? navi_mild : navi_hot);
            }
        }
        reduce_NaviOctree(heat);
        int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, (int3) { i, 0, j }, chunk);
    }
    return terrain;
}

static void zox_tst_perf_path_check(ecs* world) {
    const int last = zox_tst_path_chunks * 16 - 1;
    for (byte i = 0; i < 4; i++) {
        const byte hills = i & 1, is_shut = i / 2;
        const entity terrain = zox_tst_path_field(world, hills);
        const int end = is_shut ? last : last / 2;
        const int3 from = { 2, zox_tst_path_hill(2, 2, hills), 2 }, to = { end, zox_tst_path_hill(end, end, hills), end };
        PathPlaces places = { 0 };
        PathWaypoints way = { 0 };
        const double began = current_time_in_seconds();
        NaviReader reader = navi_reader(world, terrain);
        navi_path_begin(&reader, from, &places);
        int frames = 1, found;
        double most = 0;
        for (double frame = current_time_in_seconds(), now; (found = navi_path_search(&reader, to, 32, navi_path_most, &places)) == navi_path_going; frames++) {
            now = current_time_in_seconds();
            most = now - frame > most ? now - frame : most;
            frame = now;
        }
        const double searched = current_time_in_seconds();
        if (found != navi_path_none) {
            navi_path_way(&reader, from, to, 0.3f, &places, found, &way);
        }
        const double ended = current_time_in_seconds();
        const char* name = is_shut ? (hills ? "hills shut" : "flat shut") : hills ? "hills" : "flat";
        zox_log("[%s]: [%i] places, [%i] frames, [%i] points", name, places.length, frames, way.length);
        char what[32];
        snprintf(what, sizeof(what), "%s, places", name);
        zox_tst_perf(what, places.length, "places");
        snprintf(what, sizeof(what), "%s, a frame", name);
        zox_tst_perf(what, (searched - began) * 1000000 / frames, "us");
        snprintf(what, sizeof(what), "%s, slowest", name);
        zox_tst_perf(what, most * 1000000, "us");
        snprintf(what, sizeof(what), "%s, its way", name);
        zox_tst_perf(what, (ended - searched) * 1000000, "us");
        zox_tst_check(is_shut ? !way.length : way.length > 0, "[%s] has a way of [%i] points", name, way.length);
        dispose_PathPlaces(&places);
        dispose_PathWaypoints(&way);
        for (byte x = 0; x < zox_tst_path_chunks; x++) for (byte z = 0; z < zox_tst_path_chunks; z++) {
            zox_delete(int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, (int3) { x, 0, z }));
        }
        zox_delete(terrain);
    }
}
