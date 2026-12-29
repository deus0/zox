// a terrain keeps its edits from now on, and reads those its realm's folder has
void terrain_keep_edits(ecs* world, entity terrain) {
    EditsLinks links = { .value = create_int3_hashmap(64) };
    zox_set_ptr(terrain, EditsLinks, links);
    dispose_EditsLinks(&links);
    zox_setv(terrain, EditsNew, 0);
    zox_add(terrain, EditsUnread);
}

// what has a place's edits, 0 if it has none
entity terrain_edits_at(ecs* world, entity terrain, int3 place) {
    const EditsLinks* links = zox_has(terrain, EditsLinks) ? zox_get(terrain, EditsLinks) : NULL;
    const entity e = links && links->value ? int3_hashmap_get(links->value, place) : 0;
    return zox_valid(e) && zox_has(e, ChunkEdits) && int3_equals(zox_getv(e, EditsPlace), place) ? e : 0;
}

static int chunk_edit_index(const ChunkEdits* edits, byte3 position) {
    for (int i = 0; i < edits->length; i++) {
        if (byte3_equals(edits->value[i].position, position)) {
            return i;
        }
    }
    return -1;
}

// a block's last edit, 0 if it has none
byte terrain_edit_at(ecs* world, entity terrain, int3 place, byte3 position, ChunkEdit* edit) {
    const entity e = terrain_edits_at(world, terrain, place);
    const int index = e ? chunk_edit_index(zox_get(e, ChunkEdits), position) : -1;
    if (index >= 0) {
        *edit = zox_get(e, ChunkEdits)->value[index];
    }
    return index >= 0;
}

// the last one of a block stays
void chunk_edits_put(ChunkEdits* edits, ChunkEdit edit) {
    const int index = chunk_edit_index(edits, edit.position);
    if (index >= 0) {
        edits->value[index] = edit;
    } else {
        add_to_ChunkEdits(edits, edit);
    }
}

// many of them, by a grid of where each block's is: a search for each took 39 ms for 5000
void chunk_edits_put_all(ChunkEdits* edits, const ChunkEdits* news, int side) {
    const int size = side * side * side;
    int* places = calloc(size, sizeof(int));    // 1 + its place in edits
    for (int i = 0; i < edits->length; i++) {
        const byte3 at = edits->value[i].position;
        places[(at.x * side + at.y) * side + at.z] = 1 + i;
    }
    for (int i = 0; i < news->length; i++) {
        const byte3 at = news->value[i].position;
        int* place = &places[(at.x * side + at.y) * side + at.z];
        if (*place) {
            edits->value[*place - 1] = news->value[i];
        } else {
            add_to_ChunkEdits(edits, news->value[i]);
            *place = edits->length;
        }
    }
    free(places);
}

// the new ones of one place, gathered as they're to be kept: from *at, 0 to begin with. 0 past the last place
//  - edits: emptied, the caller disposes it
byte terrain_next_new_edits(const EditsNew* news, int* at, int3* place, ChunkEdits* edits) {
    dispose_ChunkEdits(edits);
    for (; *at < news->length; (*at)++) {
        *place = news->value[*at].place;
        byte had = 0;
        for (int i = 0; i < *at && !had; i++) {
            had = int3_equals(news->value[i].place, *place);
        }
        if (had) {
            continue;
        }
        for (int i = (*at)++; i < news->length; i++) {
            if (int3_equals(news->value[i].place, *place)) {
                chunk_edits_put(edits, news->value[i].edit);
            }
        }
        return 1;
    }
    return 0;
}
