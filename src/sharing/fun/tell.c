// a peer has a thing no more, if it had it
static void share_tell_gone(share_peer* peer, ulong id) {
    const ulong number = trees_thing_number(&peer->told, id);
    trees_buffer entry = { 0 };
    if (number && trees_put_number(&entry, number)) {
        share_put(&peer->out, share_entry_gone, entry.data, entry.length);
        share_keep_numbers(peer, number);
    }
    free(entry.data);
}

static void share_tell_gone_all(ecs* world, ulong id) {
    iter peers = zox_each(world, SharePeer);
    while (id && zox_each_next(peers)) {
        for (int i = 0; i < peers.count; i++) {
            share_peer* peer = share_peer_of(world, peers.entities[i]);
            if (peer) {
                share_tell_gone(peer, id);
            }
        }
    }
}

// what was written goes, the names it's the first to use before it. 0: it's too big, or there was no memory
static byte share_tell_entry(share_peer* peer, byte kind, const trees_buffer* entry) {
    trees_buffer* names = &peer->told.fresh;
    if (names->length && !share_put(&peer->out, share_entry_names, names->data, names->length)) {
        return 0;
    }
    names->length = 0;
    return entry->length <= share_entry_max && share_put(&peer->out, kind, entry->data, entry->length);
}

// a thing's notes for one peer: writing them sorts and marks them, and others read them
//  - the world can be newer than they are, or the peer told whole since. What it has already is put on again as it is, and a note of
//    what it never had can't be written, so it's told whole
static byte share_peer_notes(const trees_notes* notes, trees_notes* own) {
    *own = (trees_notes) { .count = notes->count, .branch_count = notes->branch_count };
    own->fields = malloc((notes->count + 1) * sizeof(*own->fields));
    own->branches = malloc((notes->branch_count + 1) * sizeof(*own->branches));
    if (!own->fields || !own->branches) {
        return 0;
    }
    if (notes->count) {
        memcpy(own->fields, notes->fields, notes->count * sizeof(*own->fields));
    }
    if (notes->branch_count) {
        memcpy(own->branches, notes->branches, notes->branch_count * sizeof(*own->branches));
    }
    return 1;
}

static byte share_tell_changes(ecs* world, share_peer* peer, entity root, ulong number, const trees_notes* notes) {
    if (!notes->count && !notes->branch_count) {
        return 1;
    }
    trees_notes own;
    trees_buffer changes = { .form = share_form(&peer->told, 0) }, entry = { 0 };
    byte ok = share_peer_notes(notes, &own) && trees_encode_changes(world, &changes, root, &own, 1);
    if (ok && changes.length) {
        ok = trees_put_number(&entry, number) && trees_put(&entry, changes.data, changes.length) &&
            share_tell_entry(peer, share_entry_changes, &entry);
    }
    free(own.fields);
    free(own.branches);
    free(changes.data);
    free(entry.data);
    return ok;
}

// the first of a thing's members that's made from what isn't share_kind, 0 none
static entity share_untold_member(ecs* world, entity root, entity member) {
    const entity base = zox_getp(world, member), source = zox_get_link(world, member, SharedSource);
    if (!share_id(world, member) || (member != root && zox_has(member, SharedRoot))) {
        return 0;
    }
    if ((base && !share_takes(world, 0, root, base)) || (source && !share_takes(world, 0, root, source))) {
        return member;
    }
    entity_array_d* children = share_children(world, member);
    entity found = 0;
    for (size_t i = 0; i < children->size && !found; i++) {
        found = share_untold_member(world, root, children->data[i]);
    }
    dispose_entity_array_d(children);
    return found;
}

// a peer has a thing as it is now: its changes, whole if it wasn't there, or nothing if it has it and nothing's noted (notes NULL)
static void share_tell_peer(ecs* world, share_peer* peer, entity root, const trees_notes* notes) {
    const ulong id = share_id(world, root), number = trees_thing_number(&peer->told, id);
    if (number && !notes && !peer->told.things[number - 1].stale) {
        return;
    }
    peer->behind |= peer->out.length > share_waiting_max;
    if (peer->behind) {     // it's told after
        if (number) {
            peer->told.things[number - 1].stale = 1;
        }
        return;
    }
    if (number && !peer->told.things[number - 1].stale && !notes->overflow && share_tell_changes(world, peer, root, number, notes)) {
        return;
    }
    share_tell_gone(peer, id);
    trees_buffer tree = { .form = share_form(&peer->told, 0) };
    const byte ok = trees_encode(world, &tree, root, root, 0, 0, 1) && share_tell_entry(peer, share_entry_tree, &tree);
    if (!ok) {
        const entity member = share_untold_member(world, root, root), base = member ? zox_getp(world, member) : 0;
        if (member) {
            zox_loge("[share] [%s] can't be told: its [%s] is made from [%s], which isn't share_kind", zox_getn(root), zox_getn(member), base ? zox_getn(base) : "");
        } else {
            zox_loge("[share] [%s] can't be told: at [%zu] bytes of [%i] a value or a link of it can't be written", zox_getn(root), tree.length, share_entry_max);
        }
        trees_drop_thing(&peer->told, trees_thing_number(&peer->told, id));
    } else if (zox_has(root, ShareOften)) {
        zox_add(root, ShareAsked);
    }
    free(tree.data);
}

// a thing for one peer, but whose it is: one that's near, or for all. Gone if it has it and it's too far now
static void share_tell(ecs* world, entity e, share_peer* peer, entity root) {
    const ShareNotes* notes = zox_get(root, ShareNotes);
    if (!notes || !notes->value || zox_has(root, Loading) || zox_get_link(world, root, OwnerLink) == e) {
        return;
    }
    if (zox_has(e, Position3D) && !share_for_all(world, root)) {
        const ulong id = share_id(world, root);
        const byte told = id && trees_thing_number(&peer->told, id);
        const int distance = share_distance(world, peer, root);
        if (!share_near(peer, distance, told)) {
            if (told) {
                share_tell_gone(peer, id);
            }
            return;
        }
        if (!told && peer->out.length + peer->going >= share_coming_max) {
            peer->ring = byte_min(peer->ring, distance);    // it looks here again once there's room
            return;
        }
    }
    if (!notes->value->known) {
        zox_add(root, ShareIdentify);   // told once it has its IDs
        return;
    }
    share_tell_peer(world, peer, root, zox_has(root, ShareUpdate) ? &notes->value->telling : NULL);
}

// a peer goes through the things in the columns so far from one
static void share_look(ecs* world, entity e, share_peer* peer, entity terrain, int2 column, int from, int to) {
    const TunkLinks* tunks = zox_valid(terrain) ? zox_get(terrain, TunkLinks) : NULL;
    entity_array_d* things = create_entity_array_d(initial_dynamic_array_size);
    for (int x = -to; tunks && tunks->value && x <= to; x++) for (int z = -to; z <= to; z++) {
        const int distance = int2_distance((int2) { x, z }, int2_zero);
        const entity tunk = distance < from || distance > to ? 0 : int2_hashmap_get(tunks->value, (int2) { column.x + x, column.y + z });
        const Chunk3Stack* chunks = zox_valid(tunk) ? zox_get(tunk, Chunk3Stack) : NULL;
        for (int i = 0; chunks && i < chunks->length; i++) {
            if (!zox_valid(chunks->value[i]) || !zox_has(chunks->value[i], ChunkEntities)) {
                continue;
            }
            ChunkEntities* entities = (ChunkEntities*) zox_get(chunks->value[i], ChunkEntities);
            spin_lock_read(&entities->lock);    // others move from chunk to chunk on workers (chunk_link_system)
            for (int j = 0; j < entities->length; j++) {
                if (zox_valid(entities->value[j]) && zox_has(entities->value[j], SharedRoot)) {
                    entity_array_d_add(things, entities->value[j]);
                }
            }
            spin_unlock_read(&entities->lock);
        }
    }
    for (size_t i = 0; i < things->size; i++) {
        share_tell(world, e, peer, things->data[i]);
    }
    dispose_entity_array_d(things);
}

// where a peer is now: what's round it, a ring a frame, and once what was round the last place, for what's too far
static void share_tell_near(ecs* world, entity e, share_peer* peer) {
    entity terrain = zox_get_link(world, e, TerrainLink);
    int2 column = int2_zero;
    if (!zox_valid(terrain) || !zox_has(terrain, NodeDepth) || !zox_has(terrain, BlockScale)) {
        terrain = 0;
    } else {
        const int3 at = real_position_to_chunk_position(zox_getv(e, Position3D), octree_size(zox_getv(terrain, NodeDepth)),
            zox_getv(terrain, BlockScale));
        column = (int2) { at.x, at.z };
    }
    if (terrain != peer->terrain || !int2_equals(column, peer->column)) {
        const entity last_terrain = peer->terrain;
        const int2 last = peer->column;
        peer->terrain = terrain;
        peer->column = column;
        peer->ring = 0;
        share_look(world, e, peer, last_terrain, last, 0, share_near_distance + share_near_margin);
    }
    if (terrain && peer->ring <= share_near_distance && !peer->behind && peer->out.length + peer->going < share_coming_max) {
        peer->ring++;       // first: what there's no room for lowers it again
        share_look(world, e, peer, terrain, column, peer->ring - 1, peer->ring - 1);
    }
}

// what changed, or all there is for one that asked, came late or has caught up, then what it has come near
static void share_tell_all(ecs* world, entity e, share_peer* peer) {
    if (!peer->asked) {
        return;
    }
    iter things = zox_each_id(world, peer->whole ? zox_id(SharedRoot) : zox_id(ShareUpdate));
    if (peer->whole) {
        peer->whole = peer->ring = 0;
    }
    while (zox_each_next(things)) {
        for (int i = 0; i < things.count; i++) {
            share_tell(world, e, peer, things.entities[i]);
        }
    }
    if (zox_has(e, Position3D)) {
        share_tell_near(world, e, peer);
    }
}

// what's noted of a thing is for the peers to read now, what comes next is noted apart
static void share_turn(share_notes* notes) {
    const trees_notes read = notes->telling;
    trees_sort_notes(&notes->notes);
    notes->telling = notes->notes;
    notes->notes = read;
    notes->notes.count = notes->notes.branch_count = notes->notes.overflow = 0;
}
