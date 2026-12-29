// tst: chunk_edits_file, a place's edits in their file, added to as a journal: a block's last one counts and it stays short
//  - bare: a realm with a folder and three blocks, no terrain
//  - one block edited 200 times: the file has what's kept, and never over the spare ones more
//  - read by a realm whose blocks are in another order, and without one of them: they're found by their IDs, that one's left out
//  - an end torn off, as by a crash while it's written: all before it is read, and it's written whole with the next one
//  - 5000 edits in one place, more than go in one frame
//  - run: bash bsh/tst.sh chunk_edits_file
static byte zox_tst_chunk_edits_file_ready(ecs* world) {
    (void) world;
    return 1;
}

static entity zox_tst_cef_realm(ecs* world, const entity* list, byte count) {
    const entity realm = zox_new();
    BlockLinks blocks = { 0 };
    for (byte i = 0; i < count; i++) {
        add_to_BlockLinks(&blocks, list[i]);
    }
    zox_set_ptr(realm, BlockLinks, blocks);
    dispose_BlockLinks(&blocks);
    char* folder = strdup(zox_tst_path("edits"));
    zox_mkdirs(folder);
    set_FolderPath(world, realm, folder);
    free(folder);
    return realm;
}

static int zox_tst_cef_load(ecs* world, entity realm, int3 place, ChunkEdits* edits) {
    char* path = chunk_edits_path(world, realm, place);
    int written = 0;
    dispose_ChunkEdits(edits);
    chunk_edits_load(world, path, zox_get(realm, BlockLinks), 32, place, edits, &written);
    free(path);
    return written;
}

static void zox_tst_chunk_edits_file_check(ecs* world) {
    entity blocks[3];
    for (byte i = 0; i < 3; i++) {
        char id[block_id_max];
        snprintf(id, sizeof(id), "block_kept_%i", i);
        blocks[i] = zox_new();
        zox_set_name(blocks[i], id);
    }
    const entity realm = zox_tst_cef_realm(world, blocks, 3);
    const entity other = zox_tst_cef_realm(world, (entity[]) { blocks[2], blocks[0] }, 2);
    const int3 place = { -7, 0, 1200 }, far = { 1, 1, 1 };
    char* path = chunk_edits_path(world, realm, place);
    char* far_path = chunk_edits_path(world, realm, far);
    remove(path);
    remove(far_path);
    ChunkEdits edits = { 0 }, read = { 0 };
    int written = 0;
    chunk_edits_put(&edits, (ChunkEdit) { .block = blocks[1], .position = { 0, 31, 4 }, .state = chunk_edit_unsaved });
    chunk_edits_put(&edits, (ChunkEdit) { .position = { 3, 3, 3 }, .state = chunk_edit_unsaved | chunk_edit_waits });
    for (int i = 1; i <= 200; i++) {
        chunk_edits_put(&edits, (ChunkEdit) { .block = blocks[2], .position = { 9, 9, 9 }, .data = i, .placer = 2, .active = i & 1,
            .state = chunk_edit_unsaved });
        zox_tst_check(chunk_edits_save(world, realm, place, &edits, &written), "edit [%i] wasn't saved", i);
        zox_tst_check(written <= 2 * edits.length + chunk_edits_spare, "its file has [%i] of [%i]", written, edits.length);
    }
    struct stat status;
    stat(path, &status);
    zox_log("[tst] [metric] chunk_edits_file 200 edits of a block, 3 kept: [%i] written, [%i] bytes", written, (int) status.st_size);
    zox_tst_check(zox_tst_cef_load(world, realm, place, &read) == written && read.length == 3, "[%i] edits read, not 3", read.length);
    const int last = chunk_edit_index(&read, (byte3) { 9, 9, 9 }), waits = chunk_edit_index(&read, (byte3) { 3, 3, 3 });
    zox_tst_check(last >= 0 && read.value[last].data == 200 && read.value[last].placer == 2 && !read.value[last].active &&
        read.value[last].block == blocks[2], "the last edit isn't the one read");
    zox_tst_check(waits >= 0 && read.value[waits].state == chunk_edit_waits && !read.value[waits].block, "what waits for its chunk was read otherwise");
    zox_tst_cef_load(world, other, place, &read);
    zox_tst_check(read.length == 2 && chunk_edit_index(&read, (byte3) { 0, 31, 4 }) < 0 &&
        read.value[chunk_edit_index(&read, (byte3) { 9, 9, 9 })].block == blocks[2], "blocks weren't found by their IDs: [%i] edits", read.length);
    // torn
    truncate(path, status.st_size - 3);
    written = zox_tst_cef_load(world, realm, place, &read);
    zox_tst_check(read.length == 3 && read.value[chunk_edit_index(&read, (byte3) { 9, 9, 9 })].data == 199, "before the torn end [%i] were read", read.length);
    chunk_edits_put(&read, (ChunkEdit) { .position = { 1, 1, 1 }, .state = chunk_edit_unsaved });
    zox_tst_check(chunk_edits_save(world, realm, place, &read, &written) && zox_tst_cef_load(world, realm, place, &read) == 4,
        "after a torn end it wasn't written whole");
    // many
    dispose_ChunkEdits(&edits);
    for (int i = 0; i < 5000; i++) {
        add_to_ChunkEdits(&edits, (ChunkEdit) { .block = blocks[i % 3], .position = { i & 31, i >> 5 & 31, i >> 10 }, .state = chunk_edit_unsaved });
    }
    written = 0;
    const double time = current_time_in_seconds();
    chunk_edits_save(world, realm, far, &edits, &written);
    const double saved = current_time_in_seconds();
    zox_tst_check(zox_tst_cef_load(world, realm, far, &read) == 5000 && read.length == 5000, "of 5000 edits [%i] were read", read.length);
    stat(far_path, &status);
    zox_log("[tst] [metric] chunk_edits_file 5000 edits: [%i] bytes, saved in [%.2f] ms, read in [%.2f]", (int) status.st_size,
        (saved - time) * 1000, (current_time_in_seconds() - saved) * 1000);
    dispose_ChunkEdits(&edits);
    dispose_ChunkEdits(&read);
    free(path);
    free(far_path);
}
