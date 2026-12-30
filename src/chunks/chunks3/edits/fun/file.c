// A place's edits' file: frames (saves/io/fun/journal.c), each the bytes of some edits (fun/bytes.c). A block's last one is the one that counts
//  - new ones are added at its end. Past twice what's kept, or with an end that's broken, it's written again whole and short
#define chunk_edits_file "edits_%i_%i_%i.dat"
#define chunk_edits_spare 32        // older ones a file may have more than it's twice

// the place a file is of, 0 if it's no edits' file
static byte chunk_edits_file_place(const char* name, int3* place) {
    int end = 0;
    return sscanf(name, chunk_edits_file "%n", &place->x, &place->y, &place->z, &end) == 3 && end && !name[end];
}

static byte chunk_edits_are_many(int written, int kept) {
    return written > 2 * kept + chunk_edits_spare;
}

static char* chunk_edits_path(ecs* world, entity realm, int3 place) {
    const FolderPath* folder = zox_valid(realm) && zox_has(realm, FolderPath) ? zox_get(realm, FolderPath) : NULL;
    if (!folder || !folder->value[0]) {
        return NULL;
    }
    char name[64];
    snprintf(name, sizeof(name), chunk_edits_file, place.x, place.y, place.z);
    return join_path(folder->value, name);
}

static byte chunk_edits_write_frames(ecs* world, FILE* file, int3 place, const ChunkEdits* edits) {
    byte ok = 1;
    for (int at = 0; ok && at < edits->length;) {
        trees_buffer buffer = { 0 };
        const int went = chunk_edits_write(world, &buffer, place, edits->value + at, edits->length - at);
        ok = went && save_frame_write(file, buffer.data, buffer.length);
        free(buffer.data);
        at += went;
    }
    return ok;
}

// those not in it yet added to its file, or all of them written: 1 if it has them all now
byte chunk_edits_save(ecs* world, entity realm, int3 place, ChunkEdits* edits, int* written) {
    char* path = chunk_edits_path(world, realm, place);
    if (!path) {
        return 0;
    }
    ChunkEdits news = { 0 };
    for (int i = 0; i < edits->length; i++) {
        if (edits->value[i].state & chunk_edit_unsaved) {
            add_to_ChunkEdits(&news, edits->value[i]);
        }
    }
    const byte whole = chunk_edits_are_many(*written + news.length, edits->length);
    FILE* file = whole ? zox_file_begin(path) : fopen(path, "ab");
    byte ok = file && chunk_edits_write_frames(world, file, place, whole ? edits : &news);
    if (file) {
        ok = whole ? zox_file_end(file, path) && ok : !fclose(file) && ok;
    }
    if (ok) {
        *written = whole ? edits->length : *written + news.length;
        for (int i = 0; i < edits->length; i++) {
            edits->value[i].state &= ~chunk_edit_unsaved;
        }
    } else {
        zox_loge("couldn't save a chunk's edits [%s]", path);
        *written = INT_MAX / 2;     // half a frame may be at its end: it's written whole the next time
    }
    dispose_ChunkEdits(&news);
    free(path);
    return ok;
}

// a file's, 0 if it has none. written: how many it has in it, so many that it's written again if it ends broken
byte chunk_edits_load(ecs* world, const char* path, const BlockLinks* blocks, int length, int3 place, ChunkEdits* edits, int* written) {
    FILE* file = fopen(path, "rb");
    if (!file) {
        return 0;
    }
    *written = 0;
    int unknown = 0;
    for (;;) {
        byte* data;
        size_t size;
        const enum save_frame_result result = save_frame_read(file, &data, &size);
        ChunkEdits read = { 0 };
        int3 at;
        trees_cursor cursor = { .next = data, .remaining = size };
        const byte ok = result == save_frame_ready && chunk_edits_read(world, &cursor, blocks, length, &at, &read, &unknown) &&
            int3_equals(at, place);
        if (ok) {
            chunk_edits_put_all(edits, &read, length);
            *written += read.length;
        }
        dispose_ChunkEdits(&read);
        free(data);
        if (ok) {
            continue;
        }
        if (result != save_frame_end) {
            zox_logw("[%s] ends broken, its first [%i] edits are read", path, *written);
            *written = INT_MAX / 2;
        }
        break;
    }
    if (unknown) {
        zox_logw("[%s] has [%i] edits of blocks the realm hasn't, left out", path, unknown);
    }
    fclose(file);
    return edits->length > 0;
}
