// tst: npc_wander_heat, what wanders goes by the ground's heat (wander_system, navi/fun/way.c): a critter to where it's as warm or
//  warmer and now and then off it again, never colder than open ground, a monster in the mild and the cold, neither where nobody can stand
//  - bare: a chunk's heat put in by hand, cold, mild and hot strips with 0 all round, the two on its mild strip, walked by their
//    targets a minute and a half on a fixed step, longer till the critter has been off the hot and back
//  - and a critter on a place 3 blocks wide with nothing round it, a roof: it walks about up there
//  - run: bash bsh/tst.sh npc_wander_heat
#define zox_tst_heat_steps 5400
#define zox_tst_heat_steps_most (zox_tst_heat_steps * 14)   // 21 minutes: when it strays is its own
static byte zox_tst_heat_strip(int x, int z, byte roof) {
    if (roof) {
        return x > 6 && x < 10 && z > 6 && z < 10 ? navi_warm : navi_none;
    }
    return x < 1 || x > 14 || z < 1 || z > 14 ? navi_none : x < 5 ? navi_cold : x < 11 ? navi_mild : navi_hot;
}

static entity zox_tst_heat_terrain(ecs* world, byte roof) {
    const byte depth = 4;
    const entity terrain = zox_new(), chunk = zox_new();
    zox_setv(terrain, BlockScale, 1);
    zox_setv(terrain, NodeDepth, depth);
    ChunkLinks links = { .value = create_int3_hashmap(1) };
    zox_set_ptr(terrain, ChunkLinks, links);
    int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, int3_zero, chunk);
    zox_set(chunk, VoxelNodeQueue, { 0 });
    zox_set(chunk, NaviOctree, octree_leaf_init(navi_none));
    for (byte x = 0; x < 16; x++) for (byte z = 0; z < 16; z++) for (byte y = 1; y <= navi_drop; y++) {
        set_NaviOctree(zox_getm(chunk, NaviOctree), depth, (byte3) { x, y, z }, zox_tst_heat_strip(x, z, roof));
    }
    return terrain;
}

static entity zox_tst_heat_npc(ecs* world, entity terrain, entity kind) {
    const entity e = zox_new();
    zox_add(e, Npc);
    zox_add_id(e, kind);
    zox_setv(e, Behaviour, zox_behaviour_wander);
    zox_setv(e, Position3D, ((float3) { 8.5f, 1.4f, 8.5f }));
    zox_setv(e, Bounds3D, ((float3) { 0.3f, 0.4f, 0.3f }));
    zox_setv(e, TargetPosition, ((float3) { 8.5f, 1.4f, 8.5f }));
    zox_setv(e, ClockDelta, 1 / 60.0);
    zox_link(world, e, TerrainLink, terrain);
    return e;
}

static void zox_tst_wander_heat_check(ecs* world) {
    const entity terrains[] = { zox_tst_heat_terrain(world, 0), zox_tst_heat_terrain(world, 1) };
    const entity npcs[] = { zox_tst_heat_npc(world, terrains[0], zox_id(Critter)), zox_tst_heat_npc(world, terrains[0], zox_id(Monster)),
        zox_tst_heat_npc(world, terrains[1], zox_id(Critter)) };
    const char* names[] = { "critter", "monster", "critter on a roof" };
    byte least[] = { 255, 255, 255 }, most[] = { 0, 0, 0 }, colder = 0, strayed = 0, back = 0;
    float walked[3] = { 0 };
    const double time = zox_current_time;
    int steps = 0;
    for (; steps < zox_tst_heat_steps || (!back && steps < zox_tst_heat_steps_most); steps++) {
        zox_current_time += 1 / 60.0;
        zox_run(world, zox_id(wander_system));
        for (byte j = 0; j < 3; j++) {
            float3* position = &zox_getm(npcs[j], Position3D)->value;
            const byte before = zox_tst_heat_strip((int) position->x, (int) position->z, j == 2);
            const float3 way = float3_sub(zox_getv(npcs[j], TargetPosition), *position);
            const float length = float3_length(way);
            if (length > 0.01f) {
                *position = float3_add(*position, float3_scale(way, 2 / 60.0f / length));
                walked[j] += 2 / 60.0f;
            }
            const byte heat = zox_tst_heat_strip((int) position->x, (int) position->z, j == 2);
            least[j] = byte_min(least[j], heat);
            most[j] = byte_max(most[j], heat);
            colder |= !j && heat < before && !npc_strays((uint) npcs[0], zox_current_time);
        }
        const byte is_hot = zox_tst_heat_strip((int) zox_getv(npcs[0], Position3D).x, (int) zox_getv(npcs[0], Position3D).z, 0) == navi_hot;
        strayed |= most[0] == navi_hot && !is_hot;
        back |= strayed && is_hot;
    }
    zox_current_time = time;
    for (byte j = 0; j < 3; j++) {
        zox_tst_check(least[j] != navi_none, "the %s walked where nobody can stand", names[j]);
        zox_tst_check(walked[j] > 60, "the %s walked [%.0f] blocks in [%i] seconds", names[j], walked[j], steps / 60);
    }
    zox_tst_check(least[0] == navi_mild && most[0] == navi_hot, "the critter was in [%i to %i], not the mild to the hot", least[0], most[0]);
    zox_tst_check(!colder, "the critter went where it's colder while it wasn't straying");
    zox_tst_check(strayed && back, "the critter was off the hot [%i] and back [%i] in [%i] seconds", strayed, back, steps / 60);
    zox_tst_check(least[1] == navi_cold && most[1] == navi_mild, "the monster was in [%i to %i], not the cold to the mild", least[1], most[1]);
    for (byte j = 0; j < 3; j++) {
        zox_delete(npcs[j]);
    }
    for (byte j = 0; j < 2; j++) {
        zox_delete(int3_hashmap_get(zox_get(terrains[j], ChunkLinks)->value, int3_zero));
        zox_delete(terrains[j]);
    }
}
