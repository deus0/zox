// a 2D body links to the chunk it's in, which lists it (Chunk2Entities)
//  - it goes by its chunk's own place, so one whose chunk comes later is linked then, and off the land it's in none
//  - its last chunk's list is on_unlink_Chunk2Link's
void chunk2_link_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position2);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position2, position);
        const entity terrain = zox_get_link(world, e, TerrainLink), linked = zox_get_link(world, e, Chunk2Link);
        if (!zox_valid(terrain) || !zox_has(terrain, Scale1)) {
            continue;
        }
        const int2 place = chunk2_world_to_chunk(tile_at_position(position->value, zox_getv(terrain, Scale1)));
        if (zox_valid(linked) && int2_equals(zox_getv(linked, Chunk2Position), place)) {
            continue;
        }
        const entity chunk = find_chunk2(world, terrain, place);
        if (chunk == linked) {
            continue;
        }
        if (chunk) {
            add_to_Chunk2Entities(zox_getm(chunk, Chunk2Entities), e);
        }
        zox_set_link(world, e, Chunk2Link, chunk);
    }
    zox_sys_on_end();
} zoxd_system(chunk2_link_system);
