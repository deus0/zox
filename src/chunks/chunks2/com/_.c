typedef byte (*Tile2At)(lint seed, int2 tile);    // a game's 2D world: the block at a tile, 0 none
zox_tag(Chunk2);
zox_tag(Chunk2Parent);
zox_tag(Chunk2NeighborLink);
zoxc_int2(Chunk2Position);
// who is in a chunk, not whose they are: a body links to the chunk it's in, which lists it (terrains/chunks2/sys/linking.c)
//  - the lists change in zoxp_follow and zoxp_cleanup alone, so zoxp_update and zoxp_contacts read them without their lock
zoxc_arrayd_with_remove(Chunk2Entities, entity)
zox_tag(Chunk2Link);

// off its last chunk's list, however its link went: another in its place, taken off, itself deleted
void on_unlink_Chunk2Link(ecs* world, entity e, entity chunk) {
    if (zox_valid(chunk) && zox_has(chunk, Chunk2Entities)) {
        remove_from_Chunk2Entities(zox_getm(chunk, Chunk2Entities), e);
    }
}

// The chunk owns the root and all of its descendants. Leaves store TilemapIndex values.
typedef struct { void* ptr; ushort value; } TileNode;
zoxc_quadtree(TileNode, 0);

void zox_components_chunks2(ecs* world) {
    zoxd_tag(Chunk2);
    zoxd_tag(Chunk2Parent);
    zoxd_nf_links(Chunk2NeighborLink);
    zoxd_int2(Chunk2Position);
    zoxd_entitiesw(Chunk2Entities);
    zoxd_nf_link(Chunk2Link);
    zox_on_unlink(on_unlink_Chunk2Link, Chunk2Link);
    zoxd_quadtree(TileNode);
}
