// what a folder has of a place that its terrain hasn't: made in that room at another time, when it was alone. They come as another machine's do,
//  put in their chunks and told on. A block edited since is as it is now
static void chunk_edits_from_before(ecs* world, entity terrain, const char* path, const BlockLinks* blocks, int3 place) {
    ChunkEdits before = { 0 };
    int written;
    chunk_edits_load(world, path, blocks, octree_size(zox_getv(terrain, NodeDepth)), place, &before, &written);
    for (int i = 0; i < before.length; i++) {
        ChunkEdit now;
        if (!terrain_edit_at(world, terrain, place, before.value[i].position, &now)) {
            NewEdit made = { .place = place, .edit = before.value[i] };
            made.edit.state = chunk_edit_came;
            add_to_EditsNew(zox_getm(terrain, EditsNew), made);
        }
    }
    dispose_ChunkEdits(&before);
}

// a place's edits all written, over what its file had. Its chunk too, or it has its file from before, or none: they wait for it then
static void chunk_edits_begin_file(ecs* world, entity terrain, entity kept) {
    ChunkEdits* edits = zox_getm(kept, ChunkEdits);
    const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, zox_getv(kept, EditsPlace));
    const byte there = chunk_takes_edits(world, terrain, chunk);
    if (there) {
        zox_add(chunk, SaveDirty);
    }
    for (int i = 0; i < edits->length; i++) {
        edits->value[i].state |= chunk_edit_unsaved | (there ? 0 : chunk_edit_waits);
    }
    zox_setv(kept, EditsWritten, INT_MAX / 2);
    zox_add(kept, EditsUnsaved);
}

// a realm's folder is new to its terrain: all it has goes there
static void chunk_edits_begin_folder(ecs* world, entity realm, entity terrain) {
    FileList files = get_files((char*) zox_get(realm, FolderPath)->value, 1);
    for (int i = 0; i < files.count; i++) {
        int3 place;
        if (chunk_edits_file_place(files.filenames[i], &place)) {
            chunk_edits_from_before(world, terrain, files.files[i], zox_get(realm, BlockLinks), place);
        }
    }
    free_files(&files);
    const int3_hashmap* map = zox_get(terrain, EditsLinks)->value;
    for (uint b = 0; map && b < map->size; b++) {
        for (const int3_hashmap_pair* pair = map->data[b]; pair; pair = pair->next) {
            if (zox_valid(pair->value) && zox_has(pair->value, ChunkEdits)) {
                chunk_edits_begin_file(world, terrain, pair->value);
            }
        }
    }
    // and the chunks changed by what followed from others, water that flowed
    iter chunks = zox_each(world, Edited);
    while (zox_each_next(chunks)) {
        for (int i = 0; i < chunks.count; i++) {
            const entity chunk = chunks.entities[i];
            if (zox_get_parent(world, chunk) == terrain && chunk_takes_edits(world, terrain, chunk)) {
                zox_add(chunk, SaveDirty);
            }
        }
    }
}
