// tst: navi_octree, a chunk's heat (navi_build_system) from what's in it, by it and round it
//  - bare: a terrain of two chunks side by side, their lower halves stone, its realm's blocks: a stone, a road, a door, a water
//    and a torch, each only what makes it one; a zone people live in off to a side
//  - flat it's a few big nodes. Then a scene is edited in, a thing at a time by itself, and each place's heat read
//  - and an edit in the chunk beside it reaches its edge
//  - stairs up out of that one into a chunk of air over it: there's a way up them and down again
//  - run: bash bsh/tst.sh navi_octree
enum { navi_stone = 1, navi_road, navi_door, navi_water, navi_torch };
#define zox_tst_navi_depth 4
#define zox_tst_navi_top 8      // the first air over its ground
#define zox_tst_navi_stairs 10  // steps, the last few in the chunk over it
static entity zox_tst_navi_blocks[navi_torch + 1];     // by what they are, 0 air
static entity zox_tst_navi_realm, zox_tst_navi_terrain, zox_tst_navi_chunks[3], zox_tst_navi_zone;
static byte zox_tst_navi_step;

static entity zox_tst_navi_chunk(ecs* world, int3 position, byte lower) {
    const entity e = zox_new();
    zox_add(e, Chunk3);
    zox_add(e, TerrainChunk);
    zox_setv(e, ChunkPosition, position);
    zox_setv(e, NodeDepth, zox_tst_navi_depth);
    zox_setv(e, VoxelNodeLock, 0);
    zox_set(e, VoxelNodeQueue, { 0 });
    zox_set(e, VoxelNode, octree_leaf_init(0));
    zox_set(e, ChunkBlocks, { 0 });
    zox_set_parent(world, e, zox_tst_navi_terrain);
    const chunk_voxels voxels = chunk_voxels_of(world, e);
    for (byte i = 0; i < octree_length; i++) {
        const byte3 o = octree_positions[i];
        set_chunk_voxel(voxels, 1, o, zox_tst_navi_blocks[o.y ? 0 : lower], 0);
    }
    int3_hashmap_add(zox_getm(zox_tst_navi_terrain, ChunkLinks)->value, position, e);
    zox_add_id(e, zox_id(NaviOctree));
    return e;
}

static void zox_tst_navi_world(ecs* world) {
    zox_tst_navi_realm = zox_new();
    zox_tst_navi_terrain = zox_new();
    BlockLinks blocks = { 0 };
    for (byte i = navi_stone; i <= navi_torch; i++) {
        const entity block = zox_new();
        const byte solid = i == navi_stone || i == navi_road;
        zox_setv(block, BlockCollider, solid ? zox_block_solid : i == navi_door ? zox_block_open : zox_block_air);
        add_to_BlockLinks(&blocks, block);
        zox_tst_navi_blocks[i] = block;
    }
    zox_add(zox_tst_navi_blocks[navi_road], BlockRoad);
    zox_add(zox_tst_navi_blocks[navi_door], BlockDoor);
    zox_setv(zox_tst_navi_blocks[navi_water], BlockWaterLevel, 8);
    zox_setv(zox_tst_navi_blocks[navi_torch], BlockFire, float3_zero);
    zox_set_ptr(zox_tst_navi_realm, BlockLinks, blocks);
    dispose_BlockLinks(&blocks);
    zox_setv(zox_tst_navi_terrain, BlockScale, 1);
    zox_setv(zox_tst_navi_terrain, NodeDepth, zox_tst_navi_depth);
    ChunkLinks links = { .value = create_int3_hashmap(4) };
    zox_set_ptr(zox_tst_navi_terrain, ChunkLinks, links);
    zox_set_parent(world, zox_tst_navi_terrain, zox_tst_navi_realm);
    for (byte i = 0; i < 2; i++) {
        zox_tst_navi_chunks[i] = zox_tst_navi_chunk(world, (int3) { i, 0, 0 }, navi_stone);
    }
}

static inline byte zox_tst_navi_heat(ecs* world, int x, int y, int z) {
    return navi_heat_at(world, zox_tst_navi_terrain, (int3) { x, y, z });
}

static inline void zox_tst_navi_edit(ecs* world, int x, int y, int z, byte voxel) {
    terrain_queue_voxel(world, zox_tst_navi_terrain, (int3) { x, y, z }, zox_tst_navi_blocks[voxel], 0);
}

static byte zox_tst_navi_octree_ready(ecs* world) {
    const int top = zox_tst_navi_top;
    if (zox_tst_navi_step == 0) {
        zox_tst_navi_world(world);
        zox_tst_navi_chunks[2] = zox_tst_navi_chunk(world, (int3) { 1, 1, 0 }, 0);
        zox_tst_navi_step = 1;
    } else if (zox_tst_navi_step == 1) {
        zox_tst_waiting = "both chunks' heat";
        // the first is worked out with the other, not the unmade ground it would be
        if (zox_tst_navi_heat(world, 15, top, 8) == navi_unknown || zox_tst_navi_heat(world, 16, top, 8) == navi_unknown) {
            return 0;
        }
        const uint nodes = count_nodes_NaviOctree(zox_get(zox_tst_navi_chunks[0], NaviOctree));
        zox_tst_check(nodes <= 1 + 8 + 4 * 8, "a flat chunk's heat is [%u] nodes, not a few big ones", nodes);
        zox_tst_check(zox_tst_navi_heat(world, 8, top, 8) == navi_mild && zox_tst_navi_heat(world, 8, top + navi_drop - 1, 8) == navi_mild,
            "open ground's heat is [%i], a little over it [%i]", zox_tst_navi_heat(world, 8, top, 8), zox_tst_navi_heat(world, 8, top + navi_drop - 1, 8));
        zox_tst_check(!zox_tst_navi_heat(world, 8, top - 1, 8) && !zox_tst_navi_heat(world, 8, top + navi_drop, 8), "heat in the ground or high over it");
        // people live 8 blocks off its low x side
        zox_tst_navi_zone = zox_new();
        zox_add(zox_tst_navi_zone, ZoneSettled);
        zox_setv(zox_tst_navi_zone, BlockPosition2, ((int2) { -16, 8 }));
        zox_setv(zox_tst_navi_zone, ZoneSize, ((byte2) { 16, 16 }));
        for (int y = 0; y < 3; y++) {
            zox_tst_navi_edit(world, 2, top + y, 2, navi_stone);        // a wall
        }
        zox_tst_navi_edit(world, 2, top, 6, navi_stone);                // a step
        zox_tst_navi_edit(world, 2, top - 1, 9, navi_road);             // a road
        zox_tst_navi_edit(world, 2, top, 13, navi_door);
        zox_tst_navi_edit(world, 6, top, 2, navi_water);
        zox_tst_navi_edit(world, 6, top, 6, navi_torch);
        zox_tst_navi_edit(world, 6, top + 1, 10, navi_stone);           // a beam, no room under it
        for (int y = 1; y <= navi_drop + 1; y++) {
            zox_tst_navi_edit(world, 11, top - y, 11, 0);               // a pit
        }
        zox_tst_navi_step = 2;
    } else if (zox_tst_navi_step == 2) {
        zox_tst_waiting = "the wall's heat, 0";
        if (zox_tst_navi_heat(world, 2, top, 2) == navi_none) {
            for (int i = 0; i < zox_tst_navi_stairs; i++) {
                zox_tst_navi_edit(world, 20 + i, top + i, 12, navi_stone);
            }
            zox_tst_navi_edit(world, 16, top, 3, navi_torch);
            zox_tst_navi_step = 3;
        }
    } else {
        zox_tst_waiting = "its edge cold, by a torch in the chunk beside it";
        return zox_tst_navi_heat(world, 15, top, 3) == navi_cold &&
            zox_tst_navi_heat(world, 19 + zox_tst_navi_stairs, top + zox_tst_navi_stairs, 12) % navi_unknown;
    }
    return 0;
}

static byte zox_tst_navi_is_way(ecs* world, int3 from, int3 to) {
    NaviReader reader = navi_reader(world, zox_tst_navi_terrain);
    PathPlaces places = { 0 };
    navi_path_begin(&reader, from, &places);
    const int last = navi_path_search(&reader, to, 10000, 10000, &places);
    dispose_PathPlaces(&places);
    return last >= 0;
}

static void zox_tst_navi_octree_check(ecs* world) {
    const int top = zox_tst_navi_top;
    const int3 foot = { 18, top, 12 }, head = { 19 + zox_tst_navi_stairs, top + zox_tst_navi_stairs, 12 };
    zox_tst_check(zox_tst_navi_is_way(world, foot, head) && zox_tst_navi_is_way(world, head, foot), "there's no way up the stairs, or down");
    const byte grass = zox_tst_navi_heat(world, 2, top, 11), further = zox_tst_navi_heat(world, 14, top, 14);
    const struct { const char* name; byte heat, expected; } places[] = {
        { "on the step", zox_tst_navi_heat(world, 2, top + 1, 6), grass },
        { "in the step", zox_tst_navi_heat(world, 2, top, 6), navi_none },
        { "the road", zox_tst_navi_heat(world, 2, top, 9), navi_hot },
        { "the door", zox_tst_navi_heat(world, 2, top, 13), navi_hot },
        { "the water", zox_tst_navi_heat(world, 6, top, 2), navi_cold },
        { "by the torch", zox_tst_navi_heat(world, 7, top, 6), navi_cold },
        { "under the beam", zox_tst_navi_heat(world, 6, top, 10), navi_none },
        { "over the pit", zox_tst_navi_heat(world, 11, top, 11), navi_none },
        { "by the pit, +x", zox_tst_navi_heat(world, 12, top, 11), navi_cold },
        { "by the pit, -x", zox_tst_navi_heat(world, 10, top, 11), navi_cold },
        { "by the pit, +z", zox_tst_navi_heat(world, 11, top, 12), navi_cold },
        { "by the pit, -z", zox_tst_navi_heat(world, 11, top, 10), navi_cold },
        { "in the pit", zox_tst_navi_heat(world, 11, top - navi_drop - 1, 11), further },
    };
    for (byte i = 0; i < sizeof(places) / sizeof(*places); i++) {
        zox_tst_check(places[i].heat == places[i].expected, "[%s] is [%i], not [%i]", places[i].name, places[i].heat, places[i].expected);
    }
    zox_tst_check(grass > further && further > navi_mild && grass < navi_hot, "the ground by where people live is [%i], further off [%i]",
        grass, further);
}
