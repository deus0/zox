// each peer is told how those go that said so last frame: it reads them and writes its own packets
void share_moved_tell_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(SharePeer);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(SharePeer, peer);
        if (peer->value) {
            share_moved_tell(world, e, peer->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(share_moved_tell_system);

// every peer has read them
void share_moved_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], ShareMoved);
    }
    zox_sys_on_end();
} zoxd_system(share_moved_system);

// a thing against what was last said of it, share_moves_rate times a second and all in one frame, so what's said of them goes together
//  - at rest it's noted, as what changes is: by its own row, which nobody else reads or writes then (share_notes.notes)
void share_often_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_out(ShareOften);
    zox_sys_out(ShareNotes);
    const double now = zox_current_time;
    const int tick = (int) (now * share_moves_rate);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_o(ShareOften, often);
        zox_sys_o(ShareNotes, notes);
        if (often->value.tick == tick || !notes->value) {
            continue;
        }
        often->value.tick = tick;
        const byte asked = zox_has(e, ShareAsked);
        const byte says = share_often_tick(world, e, &often->value, position->value, asked, now);
        if (asked) {
            zox_remove(e, ShareAsked);
        }
        if (says == share_says_move) {
            zox_add(e, ShareMoved);
        } else if (says == share_says_rest) {
            share_note_rest(world, e, &notes->value->notes);
            zox_add(e, ShareDirty);
        }
    }
    zox_sys_on_end();
} zoxd_system(share_often_system);

// a peer's packets: a copy is its peer's alone, and is set as commands are, at the merge
void share_moved_hear_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(SharePeer);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(SharePeer, peer);
        if (peer->value && peer->value->moved.length) {
            share_moved_hear(world, e, peer->value, zox_current_time);
        }
    }
    zox_sys_on_end();
} zoxd_system(share_moved_hear_system);
