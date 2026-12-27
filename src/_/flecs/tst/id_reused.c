// tst: parent_id_reused, an entity with the id of a deleted parent is a parent of its own
//  - an npc's ui goes with it by a link (non fragmenting), and flecs left the ui's list of children behind: the next
//      entity with its id wasn't marked as a parent, so its children never heard from it, and what they'd saved of it
//      went stale as it moved table (it asserted in stream_npcs, 2026-11-11)
//  - in a world of its own, so ids are used again at once
//  - flecs patch "cleanup" (doc/engine/flecs_patches.md)
//  - run: bash bsh/tst.sh parent_id_reused
void zox_tst_id_reused_heard(ecs_iter_t* it) {
    int* heard = it->ctx;
    *heard += it->count;
}

void zox_tst_parent_id_reused_check(ecs* game_world) {
    (void) game_world;
    ecs* world = ecs_mini();
    const entity holder_link = ecs_new(world);
    ecs_add_id(world, holder_link, EcsDontFragment);
    ecs_add_id(world, holder_link, EcsExclusive);
    ecs_add_pair(world, holder_link, EcsOnDeleteTarget, EcsDelete);
    const entity value = ecs_new(world);
    const entity tag = ecs_new(world);
    const entity npc = ecs_new(world);
    const entity ui = ecs_new(world);
    const entity label = ecs_new(world);
    ecs_add_pair(world, ui, holder_link, npc);
    ecs_add_pair(world, label, EcsChildOf, ui);
    ecs_delete(world, npc);
    zox_tst_check(!ecs_is_alive(world, ui), "the ui outlived its npc");
    zox_tst_check(!ecs_is_alive(world, label), "the ui's label outlived it");
    zox_tst_check(!ecs_id_in_use(world, ecs_pair(EcsChildOf, ui)), "the ui's list of children was left behind");
    // the last ids deleted are the first used again
    entity parent = 0;
    for (byte i = 0; i < 3 && (uint) parent != (uint) ui; i++) {
        parent = ecs_new(world);
    }
    zox_tst_check((uint) parent == (uint) ui, "the ui's id wasn't used again");
    int heard = 0;
    ecs_observer(world, {
        .query.terms = {{ .id = value, .src.id = EcsUp, .trav = EcsChildOf }, { .id = tag }},
        .events = { EcsOnAdd },
        .callback = zox_tst_id_reused_heard,
        .ctx = &heard });
    const entity child = ecs_new(world);
    ecs_add_id(world, child, tag);
    ecs_add_pair(world, child, EcsChildOf, parent);
    ecs_add_id(world, parent, value);
    zox_tst_check(heard == 1, "a child heard its parent's new value [%i] times, not once", heard);
    zox_tst_check(!ecs_fini(world), "the world didn't end well");
}
