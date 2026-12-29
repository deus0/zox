// tst: npc_zone_heat, a chunk has the heat npcs walk by while they spawn in it (npc_zone_heat_system)
//  - bare: a chunk with its zone turned on, then off, and one whose zone stays off
//  - run: bash bsh/tst.sh npc_zone_heat
entity zox_tst_zone_heat_chunk = 0, zox_tst_zone_heat_off = 0;
byte zox_tst_zone_heat_on = 0;

static entity zox_tst_zone_heat_new(ecs* world, byte active) {
    const entity e = zox_new();
    zox_add(e, TerrainChunk);
    zox_setv(e, NpcSpawnZone, active);
    zox_add(e, NpcSpawnZoneDirty);
    return e;
}

static byte zox_tst_zone_heat_ready(ecs* world) {
    if (!zox_tst_zone_heat_chunk) {
        zox_tst_zone_heat_off = zox_tst_zone_heat_new(world, 0);
        zox_tst_zone_heat_chunk = zox_tst_zone_heat_new(world, 1);
        return 0;
    }
    const byte has = zox_has(zox_tst_zone_heat_chunk, NaviOctree);
    if (has && !zox_tst_zone_heat_on) {
        zox_tst_zone_heat_on = 1;
        zox_setv(zox_tst_zone_heat_chunk, NpcSpawnZone, 0);
        zox_add(zox_tst_zone_heat_chunk, NpcSpawnZoneDirty);
    }
    return zox_tst_zone_heat_on && !has;
}

static void zox_tst_zone_heat_check(ecs* world) {
    zox_tst_check(zox_tst_zone_heat_on, "a chunk npcs spawn in never had its heat");
    zox_tst_check(!zox_has(zox_tst_zone_heat_chunk, NaviOctree), "one out of their zone still has its heat");
    zox_tst_check(!zox_has(zox_tst_zone_heat_off, NaviOctree), "one they never spawned in has a heat");
    zox_delete(zox_tst_zone_heat_chunk);
    zox_delete(zox_tst_zone_heat_off);
}
