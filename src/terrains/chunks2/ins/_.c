// a 2D body on a tile terrain: its box (size) at a position, solid tiles stop it (sys/collision.c)
void set_tile_body(ecs* world, entity e, entity terrain, float2 position, float2 size) {
    zox_setv(e, Position2, position);
    zox_setv(e, LastPosition2, position);
    zox_setv(e, Size2, size);
    zox_setv(e, Grounded, ground_state_air);
    zox_set_link(world, e, TerrainLink, terrain);
}

// a terrain is made as it's come to, its rows of chunks from x to y, by the game's rule (sys/stream.c)
void set_terrain2_streamed(ecs* world, entity terrain, int2 rows, Tile2At tile_at) {
    zox_setv(terrain, Chunk2Rows, rows);
    zox_setv(terrain, Tile2Rule, tile_at);
}

// one a terrain is made round, reach columns of chunks each way
void set_streamer2(ecs* world, entity e, entity terrain, byte reach) {
    zox_setv(e, StreamerFar, reach);
    zox_set_link(world, e, StreamLink, terrain);
}
