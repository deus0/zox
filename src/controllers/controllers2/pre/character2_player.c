entity spawn_prefab_character2_player(ecs *world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("character2_player");
    zox_set_persistent_name(world, e, "character2_player");   // its saved characters name it (as character3_player)
    zox_add(e, Saver);
    zox_add(e, SaveIdentify);
    zox_add(e, PlayerCharacter);
    zox_add(e, PlayerCharacter2);
    zox_setv(e, TriggerActionB, 0);     // it talks
    zox_set(e, Movement2, { float2_zero });
    return e;
}
