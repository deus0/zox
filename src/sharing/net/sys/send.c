// into the journals, and how things go into packets of their own after: those say where the journal was
//  - with too much on its way there no more is told a peer till all of that is (share_tell_peer)
void share_send_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_out(SharePeer);
    zox_sys_out(NetJournal);
    zox_sys_in(NetJournalSent);
    zox_sys_out(NetLoose);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(SharePeer, peers);
        zox_sys_o(NetJournal, journal);
        zox_sys_i(NetJournalSent, sent);
        zox_sys_o(NetLoose, loose);
        share_peer* peer = peers->value;
        if (!peer) {
            continue;
        }
        byte kind;
        trees_cursor said;
        for (size_t at = 0; share_next_entry(&peer->out, &at, &kind, &said);) {
            byte* entry = net_put_entry(journal, zox_net_entry_shared, 1 + (int) said.remaining);
            if (entry) {
                entry[0] = kind;
                memcpy(entry + 1, said.next, said.remaining);
            }
        }
        peer->out.length = 0;
        peer->going = journal->length;
        share_numbers_heard(peer, sent->value.acked + (uint) journal->length, sent->value.acked);
        for (size_t at = 0; share_next_entry(&peer->moves, &at, &kind, &said);) {
            net_put_loose(loose, journal, sent, said.next, (int) said.remaining);
        }
        peer->moves.length = 0;
        if (!peer->behind) {
            peer->behind = journal->length > share_waiting_max;
        } else if (!journal->length) {
            peer->behind = 0;
            peer->whole = 1;
        }
    }
    zox_sys_on_end();
} zoxd_system(share_send_system);
