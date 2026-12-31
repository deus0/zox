// the tile a 2D body's middle is in, as 3D's inside_block_system: InsideBlockDirty when its block changes (eve/_.c)
//  - by the chunk it's linked to: over a chunk's side its link is a frame behind, it's looked at the frame after
void inside_block2_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position2);
    zox_sys_out(InsideBlock);
    zox_sys_out(InsideBlockPosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position2, position);
        zox_sys_o(InsideBlock, inside);
        zox_sys_o(InsideBlockPosition, iposition);
        const entity terrain = zox_get_link(world, e, TerrainLink), chunk = zox_get_link(world, e, Chunk2Link);
        if (!zox_valid(terrain) || !zox_has(terrain, Scale1)) {
            continue;
        }
        const int2 tile = tile_at_position(position->value, zox_getv(terrain, Scale1));
        if (zox_valid(chunk) && !int2_equals(zox_getv(chunk, Chunk2Position), chunk2_world_to_chunk(tile))) {
            continue;
        }
        iposition->value = (int3) { tile.x, tile.y, 0 };
        const byte index = zox_valid(chunk) ? chunk2_read_tile(world, chunk, chunk2_world_to_local(tile)) : 0;
        if (block_tile_of(world, inside->value) != index) {
            const entity block = find_block2(world, zox_get_parent(world, terrain), index);
            if (block == inside->value) {
                continue;
            }
            inside->value = block;
            zox_add(e, InsideBlockDirty);
        }
    }
    zox_sys_on_end();
} zoxd_system(inside_block2_system);
