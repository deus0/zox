// each peer is told what changed, by a worker of its own: it reads the things and writes its own numbers and buffers
void share_tell_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(SharePeer);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(SharePeer, peer);
        if (peer->value) {
            share_tell_all(world, e, peer->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(share_tell_system);

// every peer has read them
void share_update_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], ShareUpdate);
    }
    zox_sys_on_end();
} zoxd_system(share_update_system);

// what's noted is read next frame
void share_dirty_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ShareNotes);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ShareNotes, notes);
        if (notes->value) {
            share_turn(notes->value);
        }
        zox_remove(e, ShareDirty);
        zox_add(e, ShareUpdate);
    }
    zox_sys_on_end();
} zoxd_system(share_dirty_system);
