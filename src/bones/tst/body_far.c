// tst: body_far, bodies gone far (body_simulation_set) the frame they step into another chunk: each is in that chunk, its hands' grips gone
//  - what goes with SimulationNear comes off its owner beside it, not in on_body_far: an observer that moves the entity whose
//    adds are merging has flecs write them at its new row in the table it left, another's or none (tst end_game_cleanup and
//    network_join_game aborted, once in many). Only the first ever in a chunk: its link has no record yet to say it is non fragmenting.
//    The last body made goes first: it's where the other goes, and the row the other would be written at was its own
//  - run: bash bsh/tst.sh body_far
void zox_tst_body_far_check(ecs* world) {
    const int kinds[2] = { 0, 0 };
    zox_tst_balance_begin(world, kinds, 2, 1.0f / 60);
    const entity chunks[] = { zox_new(), zox_new(), zox_new() };
    for (int i = 0; i < 2; i++) {
        const entity owner = zox_tst_balance[i].body.owner;
        zox_add(owner, SkeletonOwner);
        zox_add(owner, SimulationNear);
        zox_set_link(world, owner, ChunkLink, chunks[0]);
        zox_tst_check(zox_has(owner, Grips3D), "body [%i] isn't near to begin with", i);
    }
    for (int i = 1; i >= 0; i--) {
        const entity owner = zox_tst_balance[i].body.owner, skeleton = zox_tst_balance[i].body.skeleton;
        zox_defer_begin();
        body_simulation_set(world, owner, 255);
        zox_set_link(world, owner, ChunkLink, chunks[1 + i]);
        zox_defer_end();
        zox_tst_check(zox_get_link(world, owner, ChunkLink) == chunks[1 + i], "body [%i] isn't in its next chunk", i);
        zox_tst_check(!zox_has(owner, SimulationNear) && !zox_has(skeleton, SimulationNear), "body [%i] is near still", i);
        zox_tst_check(!zox_has(owner, Grips3D), "body [%i] has its grips still", i);
    }
    zox_tst_balance_end(world, 2);
    zox_delete(chunks[0]);
    zox_delete(chunks[1]);
    zox_delete(chunks[2]);
}

void zox_tsts_body_far() {
    zox_tst_add("body_far", zox_tst_maths_ready, zox_tst_body_far_check, 20);
    zox_tst_set_setup("body_far", NULL, 1);
}
