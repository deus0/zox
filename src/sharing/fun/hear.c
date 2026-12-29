// What a peer said, done here. It's another program's word: what can't be read ends that peer, and what it may not say is left

static byte share_hear_tree(ecs* world, entity from, share_peer* peer, trees_cursor cursor, uint place) {
    trees_cursor peek = cursor;
    ulong number, id = 0;
    if (!trees_take_number(&peek, &number) || peek.remaining < 8) {
        return 0;
    }
    for (int i = 0; i < 8; i++) {
        id |= (ulong) peek.next[i] << (8 * i);
    }
    if (resolve_entity_id(world, id)) {
        zox_logw("[share] a thing that came is here already, it's left: [%llu]", (unsigned long long) id);
        return 1;
    }
    entity root = 0;
    if (!trees_replay(world, cursor, &root, &peer->waiting) || !trees_replay_links_resolve(world, &peer->waiting, &cursor.form)) {
        zox_delete_safe(root);
        return 0;
    }
    zox_link(world, root, OwnerLink, from);
    share_make_copy(world, root);
    share_notes* notes = zox_getv(root, ShareNotes);
    if (notes) {
        notes->known = 1;
    }
    share_order* order = share_order_of(peer, number);
    if (order) {
        *order = (share_order) { .told = place };
    }
    if (share_often_begin(world, root)) {
        share_steer_rest(world, root, zox_getv(root, Position3D), share_rotation(world, root));
    }
    zox_remove(root, Loading);      // its kind can go on from here
    return 1;
}

// a thing's changes. Where it came to rest isn't put on: it's steered there, or not if a newer packet has it on its way again
static byte share_hear_changes(ecs* world, share_peer* peer, entity root, ulong number, trees_cursor cursor, uint place) {
    const byte often = zox_has(root, ShareOften), turns = often && zox_has(root, Rotation3D);
    const float3 at = often ? zox_getv(root, Position3D) : float3_zero, nowhere = { FLT_MAX, FLT_MAX, FLT_MAX };
    const float4 facing = share_rotation(world, root);
    const byte members = cursor.remaining > 1 && cursor.next[1] != trees_patch_batch_fields;
    if (often) {
        zox_setm(root, Position3D, nowhere);    // to know if these say a place: none that comes is that far (trees_sound_value)
    }
    const byte ok = trees_apply_patch(world, cursor, &root, &peer->waiting) &&
        trees_replay_links_resolve(world, &peer->waiting, &cursor.form);
    if (ok && members) {
        share_make_copy(world, root);
    }
    if (!often || !zox_has(root, Position3D)) {
        return ok;
    }
    const float3 now = zox_getv(root, Position3D);
    const float4 turned = share_rotation(world, root);
    zox_setm(root, Position3D, at);
    if (!ok || float3_equals(now, nowhere)) {
        return ok;
    }
    if (turns && zox_has(root, Rotation3D)) {
        zox_setm(root, Rotation3D, facing);
    }
    share_order* order = share_order_of(peer, number);
    if (order && (!order->any || (int) (place - order->moved) > 0)) {
        *order = (share_order) { .told = place };
        share_steer_rest(world, root, now, turned);
    }
    return 1;
}

static byte share_hear_entry(ecs* world, entity from, share_peer* peer, byte kind, trees_cursor cursor, uint place) {
    if (kind == share_entry_open) {
        peer->asked = 1;
        peer->whole = 1;
        return 1;
    }
    if (!peer->opened) {
        return 0;
    }
    if (kind == share_entry_names) {
        return trees_take_names(world, cursor);
    }
    if (kind == share_entry_tree) {
        return share_hear_tree(world, from, peer, cursor, place);
    }
    ulong number;
    if ((kind != share_entry_changes && kind != share_entry_gone) || !trees_take_number(&cursor, &number) || !number) {
        return 0;
    }
    entity root = trees_find(world, &cursor.form, number);
    if (!root || !zox_has(root, SharedRoot) || !share_takes(world, from, root, 0)) {
        return !root || zox_has(root, SharedRoot);      // gone here already, left as it was here, or another's now
    }
    if (kind == share_entry_changes) {
        return share_hear_changes(world, peer, root, number, cursor, place);
    }
    const byte ok = trees_replay_link_remove_branch(world, &peer->waiting, &cursor.form, root, 0);
    zox_delete(root);
    return ok && trees_replay_links_resolve(world, &peer->waiting, &cursor.form);
}

// all that came from a peer. In a writable world
static void share_hear(ecs* world, entity from) {
    share_peer* peer = share_peer_of(world, from);
    if (!peer || zox_has(from, ShareBroken)) {
        return;
    }
    byte kind, ok = 1;
    trees_cursor entry;
    zox_add(zox_id(Shared), ShareApplying);
    for (size_t at = 0; ok && share_next_entry(&peer->in, &at, &kind, &entry);) {
        entry.form = share_form(&peer->heard, from);
        ok = share_hear_entry(world, from, peer, kind, entry, share_entry_place(&entry));
    }
    zox_remove(zox_id(Shared), ShareApplying);
    peer->in.length = 0;
    if (!ok) {
        zox_logw("[share] a peer said what can't be read [%i], nothing more is taken from it", kind);
        zox_add(from, ShareBroken);
    }
}
