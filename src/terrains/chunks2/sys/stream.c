#define stream2_most 16         // streamers of a terrain
#define stream2_kept 1          // columns further than one's made that it goes, so a step back and forth makes none

typedef struct {
    int column, reach;
} streamer2;

// columns past a streamer's reach, of the one nearest to having it: 0 or less one of them wants it
static int stream2_past(const streamer2* streamers, int count, int column) {
    int past = INT_MAX;
    for (int i = 0; i < count; i++) {
        past = int_min(past, abs(column - streamers[i].column) - streamers[i].reach);
    }
    return past;
}

// a place a streamer wants and there's no chunk at, the nearest column first. 0 there's none
static byte stream2_missing(const streamer2* streamers, int count, int2 rows, const int2* have, int have_count, int2* place) {
    int nearest = INT_MAX;
    for (int i = 0; i < count; i++) {
        for (int x = -streamers[i].reach; x <= streamers[i].reach; x++) {
            for (int y = rows.x; abs(x) < nearest && y <= rows.y; y++) {
                const int2 at = { streamers[i].column + x, y };
                int found = 0;
                while (found < have_count && !int2_equals(have[found], at)) {
                    found++;
                }
                if (found == have_count) {
                    nearest = abs(x);
                    *place = at;
                }
            }
        }
    }
    return nearest != INT_MAX;
}

// a terrain's chunks round who streams it (StreamLink): one made a frame, and all of a column left behind go
//  - what's in one comes from its rule and seed, so it's the same when it's come back to; a tile written is not kept
//  - its mesh, neighbours and scenery are its own events' work (meshing2, chunks2, scenery)
void chunk2_stream_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_query();
    zox_sys_begin();
    zox_sys_in(Tile2Rule);
    zox_sys_in(Chunk2Rows);
    zox_sys_in(Scale1);
    zox_sys_in_up(Seed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Tile2Rule, rule);
        zox_sys_i(Chunk2Rows, rows);
        zox_sys_i(Scale1, scale);
        const entity follows = zox_get_link(world, e, StreamLink), streamed = follows ? follows : e;     // a backdrop its terrain
        streamer2 streamers[stream2_most];
        int count = 0;
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(Position2);
            zox_sys_in_2(StreamerFar);
            for (int j = 0; j < it2.count; j++) {
                zox_sys_i_2(Position2, position);
                zox_sys_i_2(StreamerFar, reach);
                if (count < stream2_most && zox_get_link(world, it2.entities[j], StreamLink) == streamed) {
                    streamers[count++] = (streamer2) { chunk2_world_to_chunk(tile_at_position(position->value, scale->value)).x, reach->value };
                }
            }
        }
        zox_sys_query_end();
        if (!count) {
            continue;       // no one's there: it stays as it is
        }
        entity_array_d* chunks = zox_children_collect(world, e, zox_id(Chunk2));
        int2 have[chunks->size + 1];
        int have_count = 0;
        for (size_t j = 0; j < chunks->size; j++) {
            const int2 place = zox_getv(chunks->data[j], Chunk2Position);
            if (stream2_past(streamers, count, place.x) > stream2_kept) {
                zox_delete(chunks->data[j]);
            } else {
                have[have_count++] = place;
            }
        }
        dispose_entity_array_d(chunks);
        int2 place;
        if (stream2_missing(streamers, count, rows->value, have, have_count, &place)) {
            spawn_chunk2_ruled(world, e, place, up_Seed->value, rule->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(chunk2_stream_system);
