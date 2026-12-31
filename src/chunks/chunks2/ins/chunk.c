entity spawn_chunk2_parent(ecs* world, entity owner) {
    zox_instance(prefab_chunk2_parent);
    zox_set_unique_name(e, "chunk2_parent");
    zox_set_parent(world, e, owner);
    zox_set_link(world, e, ClockLink, owner);
    return e;
}

// During deferred setup the caller supplies each coordinate once.
// Set the initial tree on the entity so the same path works before and after a merge.
entity spawn_chunk2(ecs* world, entity parent, int2 position, const byte* tiles) {
    if (!zox_valid(parent) || !chunk2_position_valid(position) || find_chunk2(world, parent, position)) {
        return 0;
    }
    zox_instance(prefab_chunk2);
    zox_set_unique_name(e, "chunk2");
    zox_set_parent(world, e, parent);
    TileNode root;
    create_TileNode(&root);
    if (tiles) {
        from_array_TileNode(&root, chunk2_depth, tiles);
    }
    zox_set_ptr(e, TileNode, root);
    collapse_TileNode(&root);
    zox_setv(e, Chunk2Position, position);
    return e;
}

// a chunk, each tile from the game's rule (Tile2At) for its seed
entity spawn_chunk2_ruled(ecs* world, entity parent, int2 position, lint seed, Tile2At tile_at) {
    byte tiles[chunk2_length * chunk2_length];
    for (int y = 0; y < chunk2_length; y++) {
        for (int x = 0; x < chunk2_length; x++) {
            tiles[x + y * chunk2_length] = tile_at(seed, chunk2_local_to_world(position, (int2) { x, y }));
        }
    }
    return spawn_chunk2(world, parent, position, tiles);
}

// the chunks of a rectangle, from to to (both in it)
void spawn_chunks2(ecs* world, entity parent, int2 from, int2 to, lint seed, Tile2At tile_at) {
    for (int cy = from.y; cy <= to.y; cy++) {
        for (int cx = from.x; cx <= to.x; cx++) {
            spawn_chunk2_ruled(world, parent, (int2) { cx, cy }, seed, tile_at);
        }
    }
}
