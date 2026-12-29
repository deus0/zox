// what came to a connection, said here (fun/say.c)
void chat_receive_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NetEntries);
    zox_sys_in(NetJournalHeard);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NetEntries, entries);
        zox_sys_i(NetJournalHeard, heard);
        byte kind;
        PacketReader r;
        for (int at = 0; net_next_entry(entries, heard, &at, &kind, &r);) {
            if (kind == zox_net_entry_said) {
                chat_receive(world, e, &r);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(chat_receive_system);
