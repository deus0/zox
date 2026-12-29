// tst: sharing_taken, a peer that's gone has its things run here, and given up they go
//  - two copies of a kind with something only an owner has, on it and on its part, by a peer each. The first peer's is taken: it has both again
//    and no owner, the same thing. The other stays a copy, without
//  - then this machine runs nothing shared any more: the one it took goes, the copy stays
//  - run: bash bsh/tst.sh sharing_taken
static void zox_tst_sharing_taken_check(ecs* world) {
    const entity kind = zox_tst_sharing_kind(world), kinds_part = zox_get_child_by_id(world, kind, zox_id(ShareTestInt));
    zox_add(zox_id(ShareTestOwner), OwnerOnly);
    zox_add(kind, ShareTestOwner);
    zox_add(kinds_part, ShareTestOwner);
    entity peers[2], things[2], parts[2];
    for (byte i = 0; i < 2; i++) {
        peers[i] = zox_tst_sharing_peer(world);
        things[i] = zox_ins(world, kind);
        parts[i] = zox_get_child_by_id(world, things[i], zox_id(ShareTestInt));
        share(world, things[i]);
        zox_link(world, things[i], OwnerLink, peers[i]);
        zox_set(things[i], SteerTo, { { .rest = 1 } });
        share_make_copy(world, things[i]);
        zox_tst_check(!zox_has(things[i], ShareTestOwner) && !zox_has(parts[i], ShareTestOwner), "a copy has what's its owner's");
    }
    share_take_all(world, peers[0]);
    zox_delete(peers[0]);
    zox_tst_check(zox_valid(things[0]) && !share_is_copy(world, things[0]), "what was taken went with its peer, or is a copy still");
    if (!zox_valid(things[0])) {
        return;
    }
    zox_tst_check(zox_has(things[0], ShareTestOwner) && zox_has(parts[0], ShareTestOwner), "what was taken hasn't all its owner had");
    zox_tst_check(zox_has(things[0], ShareTaken) && !zox_has(things[0], SteerTo), "it isn't said to be taken, or is steered still");
    zox_tst_check(share_is_copy(world, things[1]) && !zox_has(things[1], ShareTestOwner), "another peer's was taken with it");
    share_drop_all(world);
    zox_tst_check(!zox_valid(things[0]) && zox_valid(things[1]), "given up, its own is here still, or a copy went");
}
