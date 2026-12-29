// the other side had this many bytes: they go, what's after them is next
static void net_journal_acked(NetJournal* journal, NetJournalOut* out, uint had) {
    const uint size = had - out->acked;     // it wraps round as they do
    if (!size || size > (uint) journal->length) {
        return;     // had before, or never sent
    }
    net_journal_drop(journal->value, journal->length, (int) size);
    resize_NetJournal(journal, journal->length - (int) size);
    out->acked = had;
    out->sent = int_max(0, out->sent - (int) size);
    out->next = zox_current_time + zox_net_resend_seconds;
}

// bytes that begin at a place: what follows on from what's there is added, had before or too far on is left
static void net_journal_heard(NetEntries* entries, NetJournalIn* in, uint begins, const byte* data, int size) {
    const int had = (int) (in->heard - begins);
    if (had < 0 || had >= size) {
        return;
    }
    const int length = entries->length, more = size - had;
    resize_NetEntries(entries, length + more);
    if (entries->length == length + more) {
        memcpy(entries->value + length, data + had, more);
        in->heard += more;
    }
}

// a connection's packets of this frame, out of its room's or net player's: its entries whole for this frame, last frame's gone, its loose ones too
void net_journal_receive_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in_up(SocketLink);
    zox_sys_in_up(NetSegments);
    zox_sys_in(TargetNetAddress);
    zox_sys_in(TargetNetPort);
    zox_sys_out(NetJournal);
    zox_sys_out(NetJournalSent);
    zox_sys_out(NetEntries);
    zox_sys_out(NetJournalHeard);
    zox_sys_out(NetLooseHeard);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(TargetNetAddress, ip);
        zox_sys_i(TargetNetPort, port);
        zox_sys_o(NetJournal, journal);
        zox_sys_o(NetJournalSent, sent);
        zox_sys_o(NetEntries, entries);
        zox_sys_o(NetJournalHeard, heard);
        zox_sys_o(NetLooseHeard, loose);
        resize_NetLooseHeard(loose, 0);
        NetJournalIn* in = &heard->value;
        if (in->ready) {
            net_journal_drop(entries->value, entries->length, in->ready);
            resize_NetEntries(entries, entries->length - in->ready);
            in->ready = 0;
        }
        byte answers = 0;
        NetSegment from;
        for (int at = 0; at < up_NetSegments->length; at += (int) sizeof(from) + from.size) {
            memcpy(&from, up_NetSegments->value + at, sizeof(from));
            if (from.port != port->value || !byte4_equals(from.ip, ip->value)) {
                continue;
            }
            const byte* data = up_NetSegments->value + at + sizeof(from);
            PacketReader r = packet_reader(data, from.size);
            const byte type = packet_read_byte(&r);
            const uint place = packet_read_uint(&r);
            if (!r.ok) {
                continue;
            }
            if (type == zox_packet_journal_ack) {
                net_journal_acked(journal, &sent->value, place);
            } else if (type == zox_packet_loose) {
                net_keep_loose(loose, place, data + r.at, r.size - r.at);
            } else {
                net_journal_heard(entries, in, place, data + r.at, r.size - r.at);
                answers = 1;    // had before too: the answer was lost
            }
        }
        in->ready = net_whole_entries(entries->value, entries->length);
        if (answers && up_SocketLink->value >= 0) {
            PacketWriter w = packet_writer(zox_packet_journal_ack);
            packet_write_uint(&w, in->heard);
            net_send_packet(up_SocketLink->value, ip->value, port->value, &w);
        }
    }
    zox_sys_on_end();
} zoxd_system(net_journal_receive_system);

// sends the loose ones, then what was put in a journal since, all that's out again if the other side has had none of it for a while
void net_journal_send_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in_up(SocketLink);
    zox_sys_in(TargetNetAddress);
    zox_sys_in(TargetNetPort);
    zox_sys_in(NetJournal);
    zox_sys_out(NetJournalSent);
    zox_sys_out(NetLoose);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(TargetNetAddress, ip);
        zox_sys_i(TargetNetPort, port);
        zox_sys_i(NetJournal, journal);
        zox_sys_o(NetJournalSent, sent);
        zox_sys_o(NetLoose, loose);
        net_send_loose(up_SocketLink->value, ip->value, port->value, loose);
        NetJournalOut* out = &sent->value;
        if (!journal->length || !port->value || up_SocketLink->value < 0) {
            continue;
        }
        if (out->sent && zox_current_time >= out->next) {
            out->sent = 0;
        }
        if (!out->sent) {
            out->next = zox_current_time + zox_net_resend_seconds;
        }
        while (out->sent < journal->length && out->sent < zox_net_journal_ahead) {
            const int size = int_min(zox_net_segment_max, journal->length - out->sent);
            byte packet[zox_net_packet_big];
            PacketWriter w = packet_writer(zox_packet_journal);
            packet_write_uint(&w, out->acked + out->sent);
            memcpy(packet, w.data, w.size);
            memcpy(packet + w.size, journal->value + out->sent, size);
            net_send_to(up_SocketLink->value, ip->value, port->value, packet, w.size + size);
            out->sent += size;
        }
    }
    zox_sys_on_end();
} zoxd_system(net_journal_send_system);
