// Who's near, in chunk columns round a peer, as npcs spawn. One place says who a thing is for: who joins late, who comes near and
// who goes away are all told by it
//  - a peer that has a place (Position3D) and the land it's in (TerrainLink) is told of what's near. One with no place is a client's
//    host, that has all it's told to pass it on
//  - nearest first: a peer looks round it a ring at a time (ring), the next only once most of what it was told has gone
//  - what's in a column is what its chunks hold (ChunkEntities). A thing's own is its ChunkLink's, one in no chunk is near nobody

enum {
    share_near_distance = 3,            // columns: an npc lives 3 from a player at most, and isn't drawn past it
    share_near_margin = 1,              // it's kept so much further, so one at the edge doesn't come and go
    share_coming_max = 8 * 1024         // with this much on its way to a peer nothing new comes to it: 8 kB is some 30 npcs a time
};

// whether it's for everyone: it has what's SharedAll
static byte share_for_all(ecs* world, entity root) {
    byte all = 0;
    iter it = zox_each(world, SharedAll);
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            all |= zox_has_id(root, it.entities[i]) || zox_get_link_index_internal(world, root, it.entities[i], 0);
        }
    }
    return all;
}

// columns from where a peer looks to a thing, -1 if it's in none of that land
static int share_distance(ecs* world, const share_peer* peer, entity root) {
    const entity chunk = zox_get_link(world, root, ChunkLink);
    if (!peer->terrain || !zox_valid(chunk) || zox_get_parent(world, chunk) != peer->terrain) {
        return -1;
    }
    const int3 at = zox_getv(chunk, ChunkPosition);
    return int2_distance((int2) { at.x, at.z }, peer->column);
}

// whether a peer is to have a thing it has (told), or hasn't yet
static byte share_near(const share_peer* peer, int distance, byte told) {
    return distance >= 0 && distance < (told ? share_near_distance + share_near_margin + 1 : peer->ring);
}

