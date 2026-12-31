// a terrain that's made as it's come to (sys/stream.c), else it's what its game spawned
zoxc(Tile2Rule, Tile2At);       // its tile at a place, by its realm's seed
zoxc_int2(Chunk2Rows);          // the rows of chunks it has, from x to y (both in it)

static void zox_components_tile_terrains(ecs* world) {
    zoxd(Tile2Rule);
    zoxd_int2(Chunk2Rows);
}
