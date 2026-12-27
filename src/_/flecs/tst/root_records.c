// tst: nf_root_records, a prefab's non fragmenting value and links go to its instance, and go with it when it's deleted
//  - flecs asked every record in the world for them, one a target of each link: our fork goes by the few roots and each
//      link's own targets (patches "nf root list", "nf root instantiate", doc/engine/flecs_patches.md)
//  - with many targets the prefab has nothing to do with, and an entity with the instance's id after it
//  - it passes without those patches, they're for speed: it's what they, and a newer flecs, must keep right
//  - run: bash bsh/tst.sh nf_root_records
#define zox_tst_root_targets 64

void zox_tst_root_records_count(ecs_iter_t* it) {
    int* count = it->ctx;
    *count += it->count;
}

void zox_tst_nf_root_records_check(ecs* game_world) {
    (void) game_world;
    ecs* world = ecs_mini();
    const entity value = ecs_component_init(world, &(ecs_component_desc_t) { .type = { .size = 4, .alignment = 4 } });
    ecs_add_id(world, value, EcsDontFragment);
    const entity link = ecs_new(world);
    ecs_add_id(world, link, EcsDontFragment);
    entity targets[zox_tst_root_targets];
    for (byte i = 0; i < zox_tst_root_targets; i++) {
        targets[i] = ecs_new(world);
        ecs_add_pair(world, ecs_new(world), link, targets[i]);
    }
    const entity first = targets[3];
    const entity second = targets[40];
    const entity prefab = ecs_new_w_id(world, EcsPrefab);
    const int number = 7;
    ecs_set_id(world, prefab, value, sizeof(number), &number);
    ecs_add_pair(world, prefab, link, first);
    ecs_add_pair(world, prefab, link, second);
    int values_gone = 0;
    int links_gone = 0;
    ecs_observer(world, { .query.terms = {{ .id = value }}, .events = { EcsOnRemove },
        .callback = zox_tst_root_records_count, .ctx = &values_gone });
    ecs_observer(world, { .query.terms = {{ .id = ecs_pair(link, EcsWildcard) }}, .events = { EcsOnRemove },
        .callback = zox_tst_root_records_count, .ctx = &links_gone });

    const entity e = ecs_new_w_pair(world, EcsIsA, prefab);
    const int* got = ecs_get_id(world, e, value);
    zox_tst_check(got && *got == number, "the instance's value is [%i], not its prefab's", got ? *got : -1);
    int links = 0;
    for (byte i = 0; i < zox_tst_root_targets; i++) {
        links += ecs_has_pair(world, e, link, targets[i]);
    }
    zox_tst_check(links == 2, "the instance has [%i] links, not its prefab's 2", links);
    zox_tst_check(ecs_has_pair(world, e, link, first) && ecs_has_pair(world, e, link, second), "it links to others");

    ecs_delete(world, e);
    zox_tst_check(values_gone == 1, "its value was removed [%i] times, not once", values_gone);
    zox_tst_check(links_gone == 2, "[%i] of its 2 links were removed", links_gone);
    zox_tst_check(ecs_has_pair(world, prefab, link, first) && ecs_has_id(world, prefab, value), "its prefab lost its own");

    const entity next = ecs_new(world);
    zox_tst_check((uint) next == (uint) e, "its id wasn't used again");
    links = 0;
    for (byte i = 0; i < zox_tst_root_targets; i++) {
        links += ecs_has_pair(world, next, link, targets[i]);
    }
    zox_tst_check(!links && !ecs_has_id(world, next, value), "the next entity with its id began with [%i] of its links", links);
    zox_tst_check(!ecs_fini(world), "the world didn't end well");
}
