// whether an edit a peer made is taken: any is. How far a player is trusted goes here later, as share_takes
static byte edits_takes(ecs* world, entity peer, int3 place, const ChunkEdit* edit) {
    (void) world;
    (void) peer;
    (void) place;
    (void) edit;
    return 1;
}

// what came to a connection this frame put with its terrain's new ones. 1 if it asked for all there are
//  - one of a block that's not in the realm here is left out: its number would be another's, or nothing's
static byte edits_hear(ecs* world, entity from, entity terrain, const BlockLinks* blocks, EditsNew* news) {
    const NetEntries* entries = zox_get(from, NetEntries);
    const NetJournalHeard* heard = zox_get(from, NetJournalHeard);
    const byte type = zox_getv(zox_id(EditsAsked), NetSaidType);
    byte asked = 0, kind;
    PacketReader r;
    for (int at = 0; net_next_entry(entries, heard, &at, &kind, &r);) {
        if (kind != zox_net_entry_said) {
            continue;
        }
        packet_read_byte(&r);
        if (packet_read_byte(&r) != type || !r.ok) {
            continue;
        }
        if (r.at == r.size) {
            asked = 1;
            continue;
        }
        trees_cursor cursor = { .next = r.data + r.at, .remaining = r.size - r.at };
        ChunkEdits edits = { 0 };
        int3 place;
        int unknown = 0;
        if (!chunk_edits_read(world, &cursor, blocks, octree_size(zox_getv(terrain, NodeDepth)), &place, &edits, &unknown)) {
            zox_logw("[net] edits came that can't be read, left out");
            resize_ChunkEdits(&edits, 0);
        }
        if (unknown) {
            zox_logw("[net] [%i] edits came of blocks this realm hasn't, left out", unknown);
        }
        for (int i = 0; i < edits.length; i++) {
            NewEdit made = { .place = place, .edit = edits.value[i] };
            made.edit.state = chunk_edit_came;
            made.edit.placer = 0;       // a player's number there is another's here
            if (edits_takes(world, from, place, &made.edit)) {
                add_to_EditsNew(news, made);
            }
        }
        dispose_ChunkEdits(&edits);
    }
    return asked;
}
