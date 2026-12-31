// tst: path_search, the way to somewhere over the ground's heat (navi/fun/path.c, sys/path.c)
//  - bare: chunks' heats made up from little maps, two chunks wide, a letter a block; a way is checked against its map, a block at a time
//  - they lie below zero, but for the second chunk's x
//  - round a wall by its gap; up a hill by its step, not where it's two blocks up nor where there's no room to hop; along a road that's
//    longer; none into a sealed room, nor over a chunk with no heat, nor past the places it's let get to
//  - a search done a place at a time finds what one done at once does; over open ground it goes about straight, by a few places
//  - asked for by an npc: some of it a frame, and one asked for meanwhile is the one it gets
//  - run: bash bsh/tst.sh path_search
#define zox_tst_path_ground 4
#define zox_tst_path_off -16     // where a map begins, x y and z
#define zox_tst_path_wide 32
#define zox_tst_path_long 16

// . open ground, = a road, 1 and 2 ground so many blocks up, _ ground with room to stand but not to hop, # nobody can stand
typedef struct {
    const char* name;
    const char* rows[zox_tst_path_long];
    int2 from, to;
    byte is_way;
} PathMap;

static const PathMap zox_tst_path_maps[] = {
    { "a wall", {
        "................................",
        "...............#................",
        "...............#................",
        "...............#................",
        "...............#................",
        "...............#................",
        "...............#................",
        "...............#................",
        "...............#................",
        "...............#................",
        "...............#................",
        "...............#................",
        "...............#................",
        "...............#................",
        "...............#................",
        "...............#................" }, { 4, 12 }, { 27, 12 }, 1 },
    { "a hill", {
        "............22222222222.........",
        "............22222222222.........",
        "............22222222222.........",
        "...........122222222222.........",
        "............22222222222.........",
        "............22222222222.........",
        "............22222222222.........",
        "............22222222222.........",
        "............22222222222.........",
        "............22222222222.........",
        "............22222222222.........",
        "..........._122222222222........",
        "............22222222222.........",
        "............22222222222.........",
        "............22222222222.........",
        "............22222222222........." }, { 4, 11 }, { 18, 11 }, 1 },
    { "a road", {
        "................................",
        "................................",
        "................................",
        "................................",
        "......====================......",
        "......====================......",
        "......==................==......",
        "......==................==......",
        "......==................==......",
        "......==................==......",
        "......==................==......",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................" }, { 6, 10 }, { 25, 10 }, 1 },
    { "a sealed room", {
        "................................",
        "................................",
        "................................",
        "................................",
        "..................######........",
        "..................#....#........",
        "..................#....#........",
        "..................#....#........",
        "..................#....#........",
        "..................######........",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................" }, { 4, 7 }, { 20, 7 }, 0 },
    { "open ground", {
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................" }, { 2, 2 }, { 29, 13 }, 1 },
};
#define zox_tst_path_maps_count (byte) (sizeof(zox_tst_path_maps) / sizeof(*zox_tst_path_maps))
static entity zox_tst_path_terrains[zox_tst_path_maps_count], zox_tst_path_npc;
static byte zox_tst_path_asked, zox_tst_path_part;

static inline char zox_tst_path_at(const PathMap* map, int x, int z) {
    return x < 0 || z < 0 || x >= zox_tst_path_wide || z >= zox_tst_path_long ? '#' : map->rows[z][x];
}

static inline int zox_tst_path_height(char c) {
    return zox_tst_path_ground + (c == '1' ? 1 : c == '2' ? 2 : 0);
}

static entity zox_tst_path_terrain(ecs* world, const PathMap* map) {
    const byte depth = 4;
    const entity terrain = zox_new();
    zox_setv(terrain, BlockScale, 1);
    zox_setv(terrain, NodeDepth, depth);
    ChunkLinks links = { .value = create_int3_hashmap(2) };
    zox_set_ptr(terrain, ChunkLinks, links);
    for (byte i = 0; i < 2; i++) {
        const entity chunk = zox_new();
        zox_set(chunk, VoxelNodeQueue, { 0 });
        zox_set(chunk, NaviOctree, octree_leaf_init(navi_none));
        NaviOctree* heat = zox_getm(chunk, NaviOctree);
        for (byte x = 0; x < 16; x++) for (byte z = 0; z < 16; z++) {
            const char c = zox_tst_path_at(map, i * 16 + x, z);
            const byte ground = zox_tst_path_height(c);
            for (byte y = ground; c != '#' && y < ground + (c == '_' ? 2 : navi_drop); y++) {
                set_NaviOctree(heat, depth, (byte3) { x, y, z }, c == '=' ? navi_hot : navi_mild);
            }
        }
        reduce_NaviOctree(heat);
        int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, (int3) { i - 1, -1, -1 }, chunk);
    }
    return terrain;
}

static inline int3 zox_tst_path_block(const PathMap* map, int2 at) {
    return int3_add(int3_single(zox_tst_path_off), (int3) { at.x, zox_tst_path_height(zox_tst_path_at(map, at.x, at.y)), at.y });
}

// a map's way, searched so many places at a time; how many times it went on
static int zox_tst_path_find(ecs* world, byte index, int count, int most, PathPlaces* places, PathWaypoints* way) {
    const PathMap* map = &zox_tst_path_maps[index];
    const entity terrain = zox_tst_path_terrains[index];
    const int3 from = zox_tst_path_block(map, map->from), to = zox_tst_path_block(map, map->to);
    NaviReader reader = navi_reader(world, terrain);
    navi_path_begin(&reader, from, places);
    int times = 1, last;
    while ((last = navi_path_search(&reader, to, count, most, places)) == navi_path_going) {
        times++;
    }
    if (last != navi_path_none) {
        navi_path_way(&reader, from, to, 0.3f, places, last, way);
    }
    return times;
}

// a way walked over its map: how much of it was on a road, or less than 0 where one can't go; and its length
static float zox_tst_path_walk(const PathMap* map, const PathWaypoints* way, float* walked) {
    float3 at = { map->from.x + 0.5f, 0, map->from.y + 0.5f };
    char stood = zox_tst_path_at(map, map->from.x, map->from.y);
    float road = 0, all = 0;
    for (int i = 0; i < way->length; i++) {
        const float3 to = { way->value[i].x - zox_tst_path_off, 0, way->value[i].z - zox_tst_path_off };
        const float length = float3_distance(at, to);
        const int steps = (int) (length * 50) + 1;
        for (int j = 1; j <= steps; j++) {
            const float3 p = float3_add(at, float3_scale(float3_sub(to, at), j / (float) steps));
            const char c = zox_tst_path_at(map, (int) p.x, (int) p.z);
            const int up = zox_tst_path_height(c) - zox_tst_path_height(stood);
            if (c == '#' || up > 1 || (up > 0 && stood == '_')) {
                return -1;
            }
            stood = c;
            road += c == '=' ? length / steps : 0;
        }
        all += length;
        if (way->value[i].y - zox_tst_path_off != zox_tst_path_height(stood)) {
            return -2;
        }
        at = to;
    }
    *walked = all;
    return all > 0 && (int) at.x == map->to.x && (int) at.z == map->to.y ? road / all : -3;
}

// an npc asks for a way into the sealed room, and as that's searched for to the other corner; then into the room again
static byte zox_tst_path_ready(ecs* world) {
    if (!zox_tst_path_npc) {
        for (byte i = 0; i < zox_tst_path_maps_count; i++) {
            zox_tst_path_terrains[i] = zox_tst_path_terrain(world, &zox_tst_path_maps[i]);
        }
        const entity e = zox_tst_path_npc = zox_new();
        zox_setv(e, Position3D, float3_add(float3_single(zox_tst_path_off), (float3) { 4.5f, zox_tst_path_ground + 0.4f, 7.5f }));
        zox_setv(e, Bounds3D, ((float3) { 0.3f, 0.4f, 0.3f }));
        zox_link(world, e, TerrainLink, zox_tst_path_terrains[3]);
        navi_path_to(world, e, float3_add(float3_single(zox_tst_path_off), (float3) { 20.5f, zox_tst_path_ground, 7.5f }));
        return 0;
    }
    const entity e = zox_tst_path_npc;
    const float3 off = float3_single(zox_tst_path_off), room = float3_add(off, (float3) { 20.5f, zox_tst_path_ground, 7.5f });
    const float3 corner = float3_add(off, (float3) { 30.5f, zox_tst_path_ground, 1.5f });
    if (zox_tst_path_asked == 0) {
        zox_tst_waiting = "a search begun";
        if (zox_has(e, PathPlaces)) {
            navi_path_to(world, e, corner);
            zox_tst_path_asked = 1;
        }
        return 0;
    }
    zox_tst_path_part |= zox_has(e, PathPlaces) && zox_get(e, PathPlaces)->value[0].done;
    zox_tst_waiting = "a search over";
    if (zox_has(e, PathGoalDirty) || zox_has(e, PathGoalUpdate) || zox_has(e, PathPlaces) || !zox_has(e, PathWaypoints)) {
        return 0;
    }
    const PathWaypoints* way = zox_get(e, PathWaypoints);
    if (zox_tst_path_asked == 1) {
        zox_tst_check(way->length && float3_equals(way->value[way->length - 1], corner),
            "asked for another way meanwhile it has one of [%i] points, not to there", way->length);
        navi_path_to(world, e, room);
        zox_tst_path_asked = 2;
        return 0;
    }
    zox_tst_check(zox_tst_path_part, "all of a search was done in a frame");
    zox_tst_check(!way->length, "it has a way of [%i] points into a sealed room", way->length);
    return 1;
}

static void zox_tst_path_check(ecs* world) {
    for (byte i = 0; i < zox_tst_path_maps_count; i++) {
        const PathMap* map = &zox_tst_path_maps[i];
        PathPlaces places = { 0 }, slow_places = { 0 }, few_places = { 0 };
        PathWaypoints way = { 0 }, slow = { 0 }, few = { 0 };
        zox_tst_path_find(world, i, 100000, 100000, &places, &way);
        float walked = 0;
        const float road = zox_tst_path_walk(map, &way, &walked);
        zox_log("%s: [%i] places, [%i] points, [%.2f] of it road", map->name, places.length, way.length, road);
        for (int j = 0; j < way.length; j++) {
            zox_log("   to [%.1f %.1f %.1f]", way.value[j].x, way.value[j].y, way.value[j].z);
        }
        zox_tst_check(map->is_way ? road >= 0 : !way.length, "[%s] has a way of [%i] points, walked [%.2f]", map->name, way.length, road);
        const int times = zox_tst_path_find(world, i, 1, 100000, &slow_places, &slow);
        zox_tst_check(times > 5 && slow.length == way.length && (!way.length || !memcmp(slow.value, way.value, way.length * sizeof(float3))),
            "[%s] a place at a time, [%i] times, has a way of [%i] points, not the [%i]", map->name, times, slow.length, way.length);
        zox_tst_path_find(world, i, 100000, 8, &few_places, &few);
        zox_tst_check(!few.length, "[%s] has a way over the places it's let get to", map->name);
        if (map->rows[4][6] == '=') {
            zox_tst_check(road > 0.95f, "the way was on the road for [%.2f] of it", road);
        }
        if (i == zox_tst_path_maps_count - 1) {
            const float straight = float2_distance((float2) { map->from.x, map->from.y }, (float2) { map->to.x, map->to.y });
            zox_tst_check(walked < straight * 1.1f && places.length <= 32, "over open ground it went [%.1f] for [%.1f] by [%i] places",
                walked, straight, places.length);
        }
        dispose_PathPlaces(&places);
        dispose_PathPlaces(&slow_places);
        dispose_PathPlaces(&few_places);
        dispose_PathWaypoints(&way);
        dispose_PathWaypoints(&slow);
        dispose_PathWaypoints(&few);
    }
    // asked anew as its last search ends, both landing at one merge: the new one goes on
    const entity e = zox_tst_path_npc;
    PathPlaces over = { 0 };
    add_to_PathPlaces(&over, (PathPlace) { .size = 1, .done = 1 });
    zox_set_ptr(e, PathPlaces, over);
    dispose_PathPlaces(&over);
    zox_add(e, PathGoalUpdate);
    zox_defer_begin();
    zox_run(world, zox_id(path_begin_system));
    zox_run(world, zox_id(path_search_system));
    zox_defer_end();
    zox_tst_check(zox_has(e, PathPlaces) && !zox_get(e, PathPlaces)->value[0].done, "a search begun as the last one ended is lost");
    // by the room's corner, 0.14 blocks off it
    NaviReader reader = navi_reader(world, zox_tst_path_terrains[3]);
    const int3 by = zox_tst_path_block(&zox_tst_path_maps[3], (int2) { 11, 9 }), past = zox_tst_path_block(&zox_tst_path_maps[3], (int2) { 19, 2 });
    zox_tst_check(navi_path_straight_cost(&reader, by, past, 0.1f) < FLT_MAX && navi_path_straight_cost(&reader, by, past, 0.3f) == FLT_MAX,
        "a thin one fits by the corner and a wide one doesn't");
    // the chunk between it and its goal with no heat
    const entity terrain = zox_tst_path_terrains[zox_tst_path_maps_count - 1];
    zox_remove(int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, (int3) { 0, -1, -1 }), NaviOctree);
    PathPlaces places = { 0 };
    PathWaypoints way = { 0 };
    zox_tst_path_find(world, zox_tst_path_maps_count - 1, 100000, 100000, &places, &way);
    zox_tst_check(!way.length, "there's a way over ground nothing's known of");
    dispose_PathPlaces(&places);
    zox_delete(zox_tst_path_npc);
    for (byte i = 0; i < zox_tst_path_maps_count; i++) {
        for (byte j = 0; j < 2; j++) {
            zox_delete(int3_hashmap_get(zox_get(zox_tst_path_terrains[i], ChunkLinks)->value, (int3) { j - 1, -1, -1 }));
        }
        zox_delete(zox_tst_path_terrains[i]);
    }
}
