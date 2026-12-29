// a place's edits into a connection's journal, as many pieces as they take
static void edits_say(ecs* world, entity connection, byte by, int3 place, const ChunkEdits* edits) {
    for (int at = 0; at < edits->length;) {
        trees_buffer buffer = { 0 };
        const int went = chunk_edits_write(world, &buffer, place, edits->value + at, edits->length - at);
        if (went) {
            net_say(world, connection, by, zox_getv(zox_id(EditsAsked), NetSaidType), buffer.data, (int) buffer.length);
        }
        free(buffer.data);
        if (!went) {
            return;
        }
        at += went;
    }
}

// asks a host for all of them
static void edits_ask(ecs* world, entity connection, byte by) {
    net_say(world, connection, by, zox_getv(zox_id(EditsAsked), NetSaidType), "", 0);
}

// a frame's new ones, to each of these connections
static void edits_say_new(ecs* world, const entity* to, uint count, byte by, const EditsNew* news) {
    ChunkEdits edits = { 0 };
    int3 place;
    for (int at = 0; count && terrain_next_new_edits(news, &at, &place, &edits);) {
        for (uint i = 0; i < count; i++) {
            edits_say(world, to[i], by, place, &edits);
        }
    }
    dispose_ChunkEdits(&edits);
}

static void edits_mark_unheard(EditsNew* news) {
    for (int i = 0; i < news->length; i++) {
        news->value[i].edit.state |= chunk_edit_unheard;
    }
}

// those of a terrain no host has said
static void edits_say_unheard(ecs* world, entity host, byte by, entity terrain) {
    const int3_hashmap* map = zox_get(terrain, EditsLinks)->value;
    for (uint b = 0; map && b < map->size; b++) {
        for (const int3_hashmap_pair* pair = map->data[b]; pair; pair = pair->next) {
            if (!zox_valid(pair->value) || !zox_has(pair->value, ChunkEdits)) {
                continue;
            }
            const ChunkEdits* kept = zox_get(pair->value, ChunkEdits);
            ChunkEdits unheard = { 0 };
            for (int i = 0; i < kept->length; i++) {
                if (kept->value[i].state & chunk_edit_unheard) {
                    add_to_ChunkEdits(&unheard, kept->value[i]);
                }
            }
            edits_say(world, host, by, zox_getv(pair->value, EditsPlace), &unheard);
            dispose_ChunkEdits(&unheard);
        }
    }
}
