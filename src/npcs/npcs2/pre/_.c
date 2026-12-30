entity prefab_npc2;

static void spawn_prefabs_npcs2(ecs* world) {
    zox_prefab();
    zox_prefab_name("npc2");
    zox_add(e, Npc2);
    zox_add(e, Npc2Hunts);
    zox_setv(e, Target, 0);
    zox_setv(e, ClockTime, 0);
    zox_setv(e, ClockDelta, 0);
    zox_setv(e, MoveToBuffer, 0);
    prefab_npc2 = e;
}

// drives a 2D character from now on, stopping this far from who it goes for
entity spawn_npc2(ecs* world, entity character, float buffer) {
    zox_instance(prefab_npc2);
    zox_setv(e, Target, 0);
    zox_setv(e, ClockTime, 0);
    zox_set_link(world, e, ClockLink, zox_get_link(world, character, TerrainLink));
    zox_setv(e, MoveToBuffer, buffer);
    zox_setv(character, Movement2, float2_zero);
    zox_set_parent_non_fragment(world, e, character);
    return e;
}
