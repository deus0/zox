static void chunk_edits_new_place(ecs* world, entity terrain, EditsLinks* links, int3 place, const ChunkEdits* edits, int written, byte unsaved) {
    if (zox_valid(int3_hashmap_get(links->value, place))) {
        zox_loge("edits at [%ix%ix%i] take the place of others 4096 chunks off", place.x, place.y, place.z);   // int3_hashmap.c
    }
    const entity e = zox_ins(world, prefab_chunk_edits);
    zox_set_parent_non_fragment(world, e, terrain);
    zox_setv(e, EditsPlace, place);
    zox_set_ptr(e, ChunkEdits, *edits);
    zox_setv(e, EditsWritten, written);
    if (unsaved) {
        zox_add(e, EditsUnsaved);
    }
    int3_hashmap_add(links->value, place, e);
}

// what a realm's folder has, once its blocks are there to be found by their IDs
static byte chunk_edits_read_folder(ecs* world, entity terrain, EditsLinks* links) {
    const entity realm = zox_get_link(world, terrain, BlockManagerLink);
    if (!zox_valid(realm) || !zox_has(realm, BlockLinks) || realm_generating(world, realm) || zox_has(realm, BlocksDirty)) {
        return 0;
    }
    const FolderPath* folder = zox_has(realm, FolderPath) ? zox_get(realm, FolderPath) : NULL;
    if (!folder || !folder->value[0]) {
        return 1;
    }
    FileList files = get_files((char*) folder->value, 1);
    for (int i = 0; i < files.count; i++) {
        int3 place;
        int end = 0;
        if (sscanf(files.filenames[i], chunk_edits_file "%n", &place.x, &place.y, &place.z, &end) != 3 || !end || files.filenames[i][end]) {
            continue;
        }
        ChunkEdits edits = { 0 };
        int written = 0;
        if (chunk_edits_load(world, files.files[i], zox_get(realm, BlockLinks), octree_size(zox_getv(terrain, NodeDepth)), place, &edits, &written)) {
            const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, place);
            const byte waited = chunk_takes_edits(world, terrain, chunk) && chunk_put_edits(world, chunk, &edits);
            chunk_edits_new_place(world, terrain, links, place, &edits, written, waited || chunk_edits_are_many(written, edits.length));
        }
        dispose_ChunkEdits(&edits);
    }
    free_files(&files);
    return 1;
}

static void chunk_edits_keep(ecs* world, entity terrain, EditsLinks* links, int3 place, ChunkEdits* news) {
    const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, place);
    const byte there = chunk_takes_edits(world, terrain, chunk);
    const entity kept = terrain_edits_at(world, terrain, place);
    for (int i = 0; i < news->length; i++) {
        ChunkEdit* edit = &news->value[i];
        if (edit->state & chunk_edit_came && there) {
            chunk_put_edit(world, chunk, edit);
        }
        edit->state = chunk_edit_unsaved | (edit->state & chunk_edit_unheard) |
            (edit->state & chunk_edit_came && !there ? chunk_edit_waits : 0);
        if (kept) {
            chunk_edits_put(zox_getm(kept, ChunkEdits), *edit);
        }
    }
    if (kept) {
        zox_add(kept, EditsUnsaved);
    } else {
        chunk_edits_new_place(world, terrain, links, place, news, 0, 1);
    }
}

// a frame's edits kept, and those from another machine put in their chunks
//  - none before the files are read: they'd be older, and come after
void chunk_edits_keep_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(EditsNew);
    zox_sys_out(EditsLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(EditsNew, news);
        zox_sys_o(EditsLinks, links);
        if (!links->value) {
            continue;
        }
        if (zox_has(e, EditsUnread)) {
            if (chunk_edits_read_folder(world, e, links)) {
                zox_remove(e, EditsUnread);
            }
            continue;
        }
        if (!news->length) {
            continue;
        }
        ChunkEdits edits = { 0 };
        int3 place;
        for (int at = 0; terrain_next_new_edits(news, &at, &place, &edits);) {
            chunk_edits_keep(world, e, links, place, &edits);
        }
        dispose_ChunkEdits(&edits);
        resize_EditsNew(news, 0);
    }
    zox_sys_on_end();
} zoxd_system(chunk_edits_keep_system);
