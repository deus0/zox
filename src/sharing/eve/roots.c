static void share_root_added(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const ShareNotes* before = zox_get(it->entities[i], ShareNotes);     // it was shared once
        if (before && before->value) {
            before->value->known = 0;
        } else {
            zox_setv(it->entities[i], ShareNotes, calloc(1, sizeof(share_notes)));
        }
        zox_add(it->entities[i], ShareDirty);
    }
}

// it's shared no more, or gone
static void share_root_removed(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        share_tell_gone_all(world, share_id(world, it->entities[i]));
    }
}
