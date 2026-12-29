static void on_destroyed_ShareNotes(iter* it) {
    zox_sys_begin();
    zox_sys_out(ShareNotes);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ShareNotes, notes);
        if (notes->value) {
            free(notes->value->notes.fields);
            free(notes->value->notes.branches);
            free(notes->value->telling.fields);
            free(notes->value->telling.branches);
            free(notes->value);
            notes->value = NULL;
        }
    }
}

static void on_destroyed_SharePeer(iter* it) {
    zox_sys_begin();
    zox_sys_out(SharePeer);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(SharePeer, peer);
        if (peer->value) {
            trees_numbers_free(&peer->value->told);
            trees_numbers_free(&peer->value->heard);
            free(peer->value->waiting.records);
            free(peer->value->out.data);
            free(peer->value->in.data);
            free(peer->value->moves.data);
            free(peer->value->moved.data);
            free(peer->value->orders);
            free(peer->value->gone);
            free(peer->value);
            peer->value = NULL;
        }
    }
}
