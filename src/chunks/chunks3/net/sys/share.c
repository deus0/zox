static void edits_share_host(ecs* world, entity room, entity terrain, const BlockLinks* blocks, EditsNew* news) {
    entity peers[zox_net_peers_max], told[zox_net_peers_max];
    const uint count = net_peers(world, room, peers, zox_net_peers_max);
    const byte unread = zox_has(terrain, EditsUnread);      // its own are still in their files
    uint told_count = 0;
    for (uint i = 0; i < count; i++) {
        const entity peer = peers[i];
        if (!zox_has(peer, NetJournal)) {
            continue;       // nothing is said to it or heard of it
        }
        if (edits_hear(world, peer, terrain, blocks, news)) {
            zox_add(peer, EditsAsked);
        }
        if (unread) {
            continue;
        }
        if (zox_has(peer, EditsToTell)) {
            edits_tell_some(world, peer);
        } else if (zox_has(peer, EditsAsked)) {
            edits_tell_all(world, peer, terrain);       // and what's new from this frame on
        } else {
            continue;
        }
        told[told_count++] = peer;
    }
    if (zox_getv(room, NetRoomTurn)) {
        edits_mark_unheard(news);       // another may host it too: they're asked of that one if it goes on
    }
    if (!unread) {
        edits_say_new(world, told, told_count, zox_net_host_peer, news);
    }
}

// its own are asked for, and unheard till they come back. A host that's new to it is asked for those of before too
static void edits_share_client(ecs* world, entity client, entity host, entity terrain, const BlockLinks* blocks, EditsNew* news) {
    if (!zox_has(host, NetJournal)) {
        edits_mark_unheard(news);       // not welcomed there yet
        return;
    }
    if (!zox_has(host, EditsAsked)) {
        edits_ask(world, host, zox_getv(client, NetPeerId));
        zox_add(host, EditsAsked);
        edits_say_unheard(world, host, zox_getv(client, NetPeerId), terrain);
    }
    for (int i = news->length - 1; i >= 0; i--) {
        if (news->value[i].rule) {
            remove_at_EditsNew(news, i);
        }
    }
    edits_say_new(world, &host, 1, zox_getv(client, NetPeerId), news);
    edits_mark_unheard(news);
    edits_hear(world, host, terrain, blocks, news);
}

// a room's or a net player's: what its realm's terrain has new is said, and what's heard is put with it
void edits_share_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SocketLink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SocketLink, socket);
        const byte is_host = zox_has(e, NetRoom);
        const entity host = is_host || !zox_has(e, NetJoined) ? 0 : net_host_connection(world, e);
        const entity realm = zox_get_parent(world, e);
        const entity terrain = socket->value >= 0 && zox_valid(realm) && zox_has(realm, BlockLinks) ?
            zox_get_link(world, realm, TerrainLink) : 0;
        if (!zox_valid(terrain) || !zox_has(terrain, EditsNew) || (!is_host && !host)) {
            continue;
        }
        const BlockLinks* blocks = zox_get(realm, BlockLinks);
        EditsNew* news = zox_getm(terrain, EditsNew);
        if (is_host) {
            edits_share_host(world, e, terrain, blocks, news);
        } else {
            edits_share_client(world, e, host, terrain, blocks, news);
        }
    }
    zox_sys_on_end();
} zoxd_system(edits_share_system);
