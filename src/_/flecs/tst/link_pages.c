// tst: flecs_link_pages, what a link takes doesn't grow with how many entities there are
//  - flecs keeps a sparse set of sources for each target of a link. Its pages array began at id 0: 16 bytes for every 64 ids of the
//      world, held by each target linked once. Zecho had half a gigabyte of them (doc/flecs/patches.md, sparse pages)
//  - two entities with a high id linked to one target, a source far below them, then moved from one far source to another
//  - run: bash bsh/tst.sh flecs_link_pages
#define zox_tst_link_pages_ids 20000

static int zox_tst_link_pages_of(ecs* world, entity link, entity target) {
    return flecs_component_get_sparse(flecs_components_get(world, ecs_pair(link, target)))->pages.size;
}

static void zox_tst_link_pages_check(ecs* game_world) {
    (void) game_world;
    ecs* world = ecs_mini();
    const entity link = ecs_new(world);
    ecs_add_id(world, link, EcsDontFragment);
    ecs_add_id(world, link, EcsExclusive);
    const entity low = ecs_new(world);
    for (int i = 0; i < zox_tst_link_pages_ids; i++) {
        ecs_new(world);
    }
    const entity target = ecs_new(world), other = ecs_new(world), high = ecs_new(world), next = ecs_new(world);
    ecs_add_pair(world, high, link, target);
    ecs_add_pair(world, next, link, target);
    zox_tst_check(zox_tst_link_pages_of(world, link, target) <= 4, "two links next to each other take [%i] pages",
        zox_tst_link_pages_of(world, link, target));
    // a source below the first one there: all three still found, and none that isn't linked
    ecs_add_pair(world, low, link, target);
    zox_tst_check(ecs_has_pair(world, low, link, target) && ecs_has_pair(world, high, link, target) &&
        ecs_has_pair(world, next, link, target), "a link was lost as a lower id linked");
    zox_tst_check(!ecs_has_pair(world, other, link, target), "one that never linked is linked");
    zox_tst_check(ecs_count_id(world, ecs_pair(link, target)) == 3, "the target has [%i] sources, not 3",
        ecs_count_id(world, ecs_pair(link, target)));
    // its last source gone and a far one linked: it doesn't span both
    ecs_add_pair(world, low, link, other);
    ecs_remove_pair(world, low, link, other);
    ecs_add_pair(world, high, link, other);
    zox_tst_check(ecs_has_pair(world, high, link, other) && !ecs_has_pair(world, low, link, other), "the link didn't move");
    zox_tst_check(!ecs_has_pair(world, high, link, target), "an exclusive link kept its old target");
    zox_tst_check(zox_tst_link_pages_of(world, link, other) <= 4, "a link moved to a far source takes [%i] pages",
        zox_tst_link_pages_of(world, link, other));
    ecs_delete(world, target);
    zox_tst_check(!ecs_get_target(world, next, link, 0) && !ecs_get_target(world, low, link, 0), "a link outlived its target");
    zox_tst_check(!ecs_fini(world), "the world didn't end well");
}
