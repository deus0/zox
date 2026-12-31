// What's changed is noted by who's in it, as saves do for a file: no writer calls anything
//  - watched from the first peer on (share_watch), a game nobody joins pays nothing
//  - of a copy only what came is, to be told on. Set at any other time it's a mistake: said at once, and a test fails on it

static byte share_is_applying(ecs* world) {
    return zox_has(zox_id(Shared), ShareApplying);
}

// known, or nothing's noted: no peer wanted it yet, and it goes whole first
static share_notes* share_noting(ecs* world, entity root) {
    const ShareNotes* notes = root ? zox_get(root, ShareNotes) : NULL;
    return notes && notes->value && notes->value->known ? notes->value : NULL;
}

static ulong share_id(ecs* world, entity e) {
    const ID* id = zox_get(e, ID);
    return id ? id->value : 0;
}

static void share_note_value(ecs* world, entity member, entity definition, entity target, byte removed) {
    const entity root = share_root(world, member);
    if (root && !removed && zox_has(definition, SharedAll)) {
        zox_add(root, ShareDirty);      // it's for all from now on, those far too
    }
    share_notes* notes = share_noting(world, root);
    if (!notes) {
        return;
    }
    const byte copy = zox_get_link(world, root, OwnerLink) != 0;
    if (copy && !share_is_applying(world)) {
#ifdef zox_tests
        if (!removed) {     // as one goes too
            zox_tst_check(0, "[%s] of [%s] is a copy's, only its owner sets it", zox_getn(definition), zox_getn(member));
        }
#endif
        return;
    }
    if (!copy) {
        if (!share_id(world, member)) {
            zox_add(member, ShareIdentify);     // noted once it has it
            return;
        }
        if (target && !removed && zox_alive(target) && !zox_is_prefab(target) && !share_id(world, target)) {
            zox_add(target, ShareIdentify);
        }
    }
    if (share_id(world, member)) {
        trees_note_field(world, &notes->notes, member, definition);
        zox_add(root, ShareDirty);
    }
}

static void share_note_branch(ecs* world, entity member, entity parent, byte leaving) {
    const entity root = zox_alive(member) && zox_has(member, ShareApart) ? 0 : share_root(world, parent);
    share_notes* notes = share_noting(world, root);
    if (!notes) {
        return;
    }
    if (!share_id(world, member)) {
        if (!leaving && !zox_get_link(world, root, OwnerLink)) {
            zox_add(member, ShareIdentify);
        }
        return;
    }
    trees_note_branch(world, &notes->notes, zox_id(SharedRoot), member, leaving, 0, 0);
    zox_add(root, ShareDirty);
}

// links wait for one by its ID, whoever it comes from
static void share_links_came(ecs* world, ulong id, entity e) {
    iter peers = zox_each(world, SharePeer);
    while (zox_each_next(peers)) {
        for (int i = 0; i < peers.count; i++) {
            share_peer* peer = zox_getv(peers.entities[i], SharePeer);
            if (id && peer && peer->waiting.count) {
                const byte applying = share_is_applying(world);
                zox_add(zox_id(Shared), ShareApplying);
                trees_replay_links_came(world, &peer->waiting, id, e);
                if (!applying) {
                    zox_remove(zox_id(Shared), ShareApplying);
                }
            }
        }
    }
}
