void share_receive_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NetEntries);
    zox_sys_in(NetJournalHeard);
    zox_sys_in(NetLooseHeard);
    zox_sys_out(SharePeer);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NetEntries, entries);
        zox_sys_i(NetJournalHeard, heard);
        zox_sys_i(NetLooseHeard, loose);
        zox_sys_o(SharePeer, peer);
        byte kind;
        PacketReader r;
        for (int at = 0; peer->value && net_next_entry(entries, heard, &at, &kind, &r);) {
            if (kind == zox_net_entry_shared) {
                share_heard(world, e, peer->value, net_entry_place(entries, heard, at), r.data, r.size);
            }
        }
        uint place;
        for (int at = 0; peer->value && net_next_loose(loose, &at, &place, &r);) {
            share_put_at(&peer->value->moved, place, 0, r.data, r.size);
        }
    }
    zox_sys_on_end();
} zoxd_system(share_receive_system);
