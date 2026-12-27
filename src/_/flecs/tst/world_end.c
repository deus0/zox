// tst: query_world_end, a world ended with a cached query on what prefabs pass on to their instances
//  - ending it deletes a prefab under another, and the query looked through its tables again for the instances' new
//      source, half of them gone: flecs asserted a table it had just dropped
//  - two instances in tables of their own, one of the base prefab and one of the prefab made from it
//  - in a world of its own, as it's the end of one that is tested
//  - flecs patch "fini rematch" (doc/engine/flecs_patches.md)
//  - run: bash bsh/tst.sh query_world_end
void zox_tst_query_world_end_check(ecs* game_world) {
    (void) game_world;
    ecs* world = ecs_mini();
    const entity value = ecs_component_init(world, &(ecs_component_desc_t) { .type = { .size = 4, .alignment = 4 } });
    ecs_add_pair(world, value, EcsOnInstantiate, EcsInherit);
    const entity tag = ecs_new(world);
    const entity base = ecs_new_w_id(world, EcsPrefab);
    const entity variant = ecs_new_w_id(world, EcsPrefab);
    const int number = 1;
    ecs_set_id(world, base, value, sizeof(number), &number);
    ecs_add_pair(world, variant, EcsIsA, base);
    ecs_query_t* query = ecs_query(world, { .terms = {{ .id = value }, { .id = tag }},
        .cache_kind = EcsQueryCacheAuto });
    for (byte i = 0; i < 2; i++) {
        const entity e = ecs_new(world);
        ecs_add_pair(world, e, EcsIsA, i ? base : variant);
        ecs_add_id(world, e, tag);
        ecs_add_id(world, e, ecs_new(world));
    }
    zox_tst_check(ecs_query_count(query).entities == 2, "the query found [%i] instances, not 2",
        ecs_query_count(query).entities);
    zox_tst_check(!ecs_fini(world), "the world didn't end well");
}
