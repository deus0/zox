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
